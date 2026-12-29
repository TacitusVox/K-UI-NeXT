#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Builds replay.c twice for the host, each core file with the switches that
its own make line gives it: K-UI's (KUI_TREE with KUI_LOG) and the reader
stage's (TREE with READER_LOG); then builds the trial's record with the first
and replays it with the second. usage: replay.py KUI_TREE KUI_LOG TREE READER_LOG PROGRAM OUT"""
import re
import subprocess
import sys
from pathlib import Path
kui, klog, tree, rlog, program, out = sys.argv[1:7]
here, out = Path(__file__).resolve().parent, Path(out)
out.mkdir(parents=True, exist_ok=True)
CORE = "vmu_native_program vmu_native_cache_seed vmu_native_discovery vmu_native_layout vmu_native_heap vmu_native_exit " \
       "vmu_native_patch native_sdk_sci_family vmu_native_discovery_pd109 vmu_native_discovery_pd107 " \
       "vmu_native_discovery_pd202 hash data native_scan_index vmu_native_live vmu_native_runtime vmu_native_lifetime".split()


def switches(log, name):
    text = Path(log).read_text().replace("\\\n", " ")
    for line in text.split("\n"):
        if re.search(r"-c src/core/%s\.c " % name, line):
            flags = [f for f in re.findall(r"-D(KUI_\w+(?:=[0-9x]+)?)(?= )", line) if not f.startswith("KUI_BUILD_ID")]
            return ["-D" + f for f in sorted(set(flags)) if f != "KUI_ON_CONSOLE=1"]
    return None


def build(root, log, name):
    d = out / name
    d.mkdir(exist_ok=True)
    cc = ["cc", "-std=c11", "-O1", "-w", "-I", root + "/include", "-I", root + "/src/core"]
    objects = []
    for c in CORE:
        s = switches(log, c)
        if s is None and not Path(root, "src/core", c + ".c").exists():
            continue
        if s is None:
            s = switches(log, "vmu_native_resolution_cache")
        subprocess.run(cc + s + ["-c", root + "/src/core/" + c + ".c", "-o", str(d / (c + ".o"))], check=True)
        objects.append(str(d / (c + ".o")))
    main = switches(log, "vmu_native_resolution_cache")
    subprocess.run(cc + main + [str(here / "replay.c")] + objects + ["-o", str(d / "replay")], check=True)
    print("%s: vmu_native_resolution_cache.c with KUI_NATIVE_TWIN_START %s, KUI_NATIVE_EARLY_SDK %s" % (
        name, "yes" if any("TWIN_START=1" in x for x in main) else "no",
        "yes" if "-DKUI_NATIVE_EARLY_SDK=1" in main else "no"))
    return str(d / "replay")


a = build(kui, klog, "kui")
b = build(tree, rlog, "reader")
import os
wire = str(out / "trial.record")
env = dict(os.environ)
for rules in sys.argv[7:]:
    env["RULES"] = rules
    print("K-UI, rules", rules, flush=True)
    subprocess.run([a, "build", program, wire], env=env, check=False)
print("the reader's stage code", flush=True)
sys.exit(subprocess.run([b, "check", program, wire], env=env).returncode)
