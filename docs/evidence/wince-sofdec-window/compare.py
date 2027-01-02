#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""List every byte in which the new module differs from Surfer 3, with the instruction each lies in.
usage: compare.py OUT   (build.sh's folder; sh-elf-objdump and sh-elf-nm on PATH)"""
import pathlib, subprocess, sys, zlib
o = pathlib.Path(sys.argv[1]); a, b, c = ((o / (n + ".kui")).read_bytes() for n in ("surfer3", "window", "window-oldid"))
runs = lambda x, y: [i for i in range(len(x)) if x[i] != y[i]]
assert len(a) == len(b) == len(c)
print("size %d, payload CRC32 %08X" % (len(b), zlib.crc32(b[64:])))
change = runs(a, c); print("the settings alone (same build ID): %d bytes, %d of them in the header" % (len(change), sum(i < 64 for i in change)))
for i in change: print("  %06x  %02x -> %02x" % (i, a[i], c[i]))
names = sorted(p.name for p in (o / "surfer3").glob("*.elf"))
for n in names:
    x, y, z = (subprocess.check_output(["sh-elf-objdump", "-d", str(o / w / n)], text=True).splitlines()[3:] for w in ("surfer3", "window-oldid", "window"))
    s, t = (subprocess.check_output(["sh-elf-nm", "-n", str(o / w / n)], text=True) for w in ("surfer3", "window"))
    print("%s: symbols %s, instructions that differ with the same build ID: %d" % (n, "the same" if s == t else "DIFFER", sum(p != q for p, q in zip(x, y)) + abs(len(x) - len(y))))
    fn = ""
    for p, q in zip(x, y):
        if p.endswith(">:"): fn = p.split("<")[1][:-2]
        if p != q and "scia" in n: print("   ", fn, "|", " ".join(p.split()), "|", " ".join(q.split()))
