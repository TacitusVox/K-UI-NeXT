#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The Windows CE recipes of one tree, built as ../cdda-s1-zero-tail-cache/check7_ce.py builds them (same label, options and
flattened payload), and compared with the digests of docs/evidence/cdda-b1-build/results/wince-readers.txt instead of a
second tree. Each build folder is removed after its digest is taken.
usage: ce_digests.py TREE LOGDIR PART PARTS   (.deps/kos/environ.sh sourced, sh-elf tools on PATH)"""
import ast, hashlib, os, re, shutil, subprocess, sys
from pathlib import Path
tree, logs, part, parts = Path(sys.argv[1]), Path(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4])
sys.path.insert(0, str(tree / "tools"))
import rebuild_distribution_wince as tool
from runtime_package import flatten_elf
env = {n: v for n, v in os.environ.items() if not n.startswith(("KUI_", "ARMADA_"))
       and n not in {"MAKEFLAGS", "MFLAGS", "MAKEOVERRIDES", "GNUMAKEFLAGS", "SD_PROFILE", "BUILD_ID"}}
want = {}
for line in (tree / "docs/evidence/cdda-b1-build/results/wince-readers.txt").read_text().splitlines():
    m = re.match(r"same\s+(\S+)\s+(\(.*\))$", line)
    if m:
        want[m[1]] = ast.literal_eval(m[2])
roles = tool.recipes(tree)
assert roles.keys() == want.keys() and len(want) == 24, "the recipes are not the 24 of the list"
bad, mine = 0, sorted(roles)[part::parts]
for name in mine:
    r, got = roles[name], None
    with open(logs / f"ce-{name}.log", "w") as log:
        rc = subprocess.run(["make", "-B", "-j3", "-f", r.makefile, r.target, "BUILD_ID=cecompare000", *r.options],
                            cwd=tree, env=env, stdout=log, stderr=subprocess.STDOUT).returncode
    if rc == 0:
        payload, memory = flatten_elf((tree / r.target).read_bytes())
        got = (hashlib.sha256(payload).hexdigest(), len(payload), memory)
    folder = (tree / r.target).parent
    if folder.resolve().parent == (tree / "build").resolve():
        shutil.rmtree(folder, ignore_errors=True)
    bad += got != want[name]
    print("same  " if got == want[name] else "DIFFER", name, got, "" if got == want[name] else f"want {want[name]}", flush=True)
print(f"part {part + 1} of {parts}: {len(mine)} recipes, {bad} differ or failed")
sys.exit(bad != 0)
