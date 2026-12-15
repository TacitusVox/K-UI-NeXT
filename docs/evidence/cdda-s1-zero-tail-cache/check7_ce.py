#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Fix S1, check 7's Windows CE part: docs/evidence/cdda-b2-round-1/ce_compare.py unchanged in what it builds and
compares (every distributed Windows CE reader's recipe, tools/rebuild_distribution_wince.py recipes(), built in both
trees at one build label, the flattened payloads compared), with two changes for a shared host disk that ran out
during the first run: one recipe at a time with -j1, and each recipe's build folder removed from both trees once its
payload digest is taken (make -B rebuilds it anyway).
usage: check7_ce.py OLD_TREE NEW_TREE LOGDIR"""
import hashlib, os, shutil, subprocess, sys
from pathlib import Path
old, new, logs = Path(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3])
sys.path.insert(0, str(new / "tools"))
import rebuild_distribution_wince as tool
from runtime_package import flatten_elf
LABEL = "cecompare000"
env = {n: v for n, v in os.environ.items() if not n.startswith(("KUI_", "ARMADA_"))
       and n not in {"MAKEFLAGS", "MFLAGS", "MAKEOVERRIDES", "GNUMAKEFLAGS", "SD_PROFILE", "BUILD_ID"}}
roles = tool.recipes(new)
assert tool.recipes(old).keys() == roles.keys()
bad = 0
for name in sorted(roles):
    r = roles[name]
    out = []
    for tree, tag in ((old, "old"), (new, "new")):
        with open(logs / ("ce-%s-%s.log" % (tag, name)), "w") as log:
            rc = subprocess.run(["make", "-B", "-j1", "-f", r.makefile, r.target, "BUILD_ID=" + LABEL, *r.options],
                                cwd=tree, env=env, stdout=log, stderr=subprocess.STDOUT).returncode
        if rc:
            out.append(None)
        else:
            payload, memory = flatten_elf((tree / r.target).read_bytes())
            out.append((hashlib.sha256(payload).hexdigest(), len(payload), memory))
        folder = (tree / r.target).parent
        if folder.resolve().parent == (tree / "build").resolve():
            shutil.rmtree(folder, ignore_errors=True)
    if None in out or out[0] != out[1]:
        bad += 1
    print("%s  %s  %s" % ("same  " if None not in out and out[0] == out[1] else "DIFFER", name,
                          out[0] if out[0] == out[1] else out), flush=True)
print("%d recipes, %d differ or failed" % (len(roles), bad))
sys.exit(1 if bad else 0)
