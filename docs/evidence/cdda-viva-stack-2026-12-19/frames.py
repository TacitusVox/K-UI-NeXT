# SPDX-License-Identifier: GPL-3.0-only
"""List the largest fixed stack frames in a Dreamcast program.
Usage: python3 -I frames.py 1ST_READ.BIN   (needs sh4-linux-gnu-objdump)
Reads the file in place; prints addresses and sizes only, no game bytes."""
import re, subprocess, sys
dis = subprocess.run(["sh4-linux-gnu-objdump", "-D", "-EL", "-b", "binary", "-m", "sh4",
                      "--adjust-vma=0x8c010000", sys.argv[1]],
                     capture_output=True, text=True, check=True).stdout.splitlines()
rows = []
for i, line in enumerate(dis):
    m = re.search(r"^(8c[0-9a-f]+):.*\tsub\tr(\d+),r15", line)
    if not m:
        continue
    reg, size = m.group(2), None
    for j in range(i - 1, max(0, i - 40), -1):
        k = re.search(r"mov\.[wl]\t0x[0-9a-f]+,r%s\t! ([0-9a-f]+)$" % reg, dis[j])
        if k:
            size = int(k.group(1), 16); break
        k = re.search(r"\tmov\t#(-?\d+),r%s$" % reg, dis[j])
        if k:
            size = int(k.group(1)); break
    # a real frame follows the register saves of a function prologue
    prologue = any("sts.l\tpr,@-r15" in dis[j] for j in range(max(0, i - 3), i))
    if size is not None and prologue:
        rows.append((size, m.group(1)))
for size, addr in sorted(rows, reverse=True)[:12]:
    print(f"{addr}  frame 0x{size:x} ({size} bytes)")
