# SPDX-License-Identifier: GPL-3.0-only
"""Are the stop page's fixed offsets right for this reader's low part?

usage: python3 -I page_offsets.py TREE BUILDLOG BUILD

TOY_GD_STOP_PAGE=1 prints words of the low part's record through the offsets
written into src/loader/vmu_native_passive.c (its _Static_asserts), which
were taken from another reader on 13 December. The page is only as good as
those numbers. BUILDLOG is the make log of BUILD in TREE: the low part's own
compile line for retail_async.c is taken from it, the same offsets are asked
of the compiler with the low part's switches, and both lists are compared.
"""
import os
import re
import shlex
import subprocess
import sys
import tempfile

tree, log, build = map(os.path.abspath, sys.argv[1:4])
source = open(os.path.join(tree, "src/loader/vmu_native_passive.c")).read()
asserted = re.findall(r"__builtin_offsetof\(kui_retail_async_region_type, ([\w.]+)\) == (0x[0-9A-F]+)", source)
line = next(row for row in open(log).read().replace("\\\n", " ").splitlines()
            if "src/loader/retail_async.c" in row and " -c" in row and os.path.join(build, "resident/") in row)
words = [w for w in shlex.split(line) if w not in ("-MMD", "-MP", "-g", "-Werror", "-c", "src/loader/retail_async.c")]
del words[words.index("-o"):words.index("-o") + 2]
words = [w for w in words if not w.startswith("-flto")]
with tempfile.TemporaryDirectory() as t:
    probe = os.path.join(t, "probe.c")
    with open(probe, "w") as f:
        f.write('#include "%s/src/loader/retail_async.c"\n' % tree)
        for i, (field, _) in enumerate(asserted):
            f.write(f"const unsigned probe_{i} = __builtin_offsetof(kui_retail_async_region_type, {field});\n")
    out = os.path.join(t, "probe.s")
    subprocess.run([*words, "-w", "-O0", "-S", probe, "-o", out], cwd=tree, check=True)
    text = open(out).read()
wrong = 0
for i, (field, value) in enumerate(asserted):
    found = int(re.search(rf"_probe_{i}:\s*\.long\s+(\d+)", text).group(1))
    if found != int(value, 16):
        wrong += 1
        print(f"{field}: the page reads {value}, the low part has 0x{found:X}")
print(f"{len(asserted)} offsets, {wrong} wrong")
sys.exit(1 if wrong else 0)
