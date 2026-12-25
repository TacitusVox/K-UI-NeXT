#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""rows.py PATHS.tsv > rows.h : the trial arena row for RELEASE.BIN (host check only). The arena is the bottom of the
game's own heap, 8C3D9500-8C420500. SHA-256 and size are taken from the program in place."""
import hashlib, sys
R = {"RSGAME": (0x8C212A98, 0x8C212BAC, 0x8C2F90A4, 0x8C3D9500)}
out = []
for l in open(sys.argv[1]):
    k, p = l.rstrip("\n").split("\t")
    if k not in R: continue
    b = open(p, "rb").read(); load, slot, target, arena = R[k]
    out.append("    {%du,{%s},0x%08xu,0x%08xu,0x%08xu,0x%08xu,0x%08xu,0x00047000u}" % (
        len(b), ",".join("0x%02x" % x for x in hashlib.sha256(b).digest()), load, load + 2, slot, target, arena))
print("#define KUI_VMU_NATIVE_HEAP_TEST_ARENA_PLAN \\\n" + ", \\\n".join(out))
