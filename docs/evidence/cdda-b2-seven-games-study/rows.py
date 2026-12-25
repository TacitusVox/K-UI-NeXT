#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""rows.py PATHS.tsv > rows.h : seven arena rows for records.c. The borrowed call is each program's own; the arena,
8CF90000-8CFD7000, is a PLACEHOLDER for the host check only. SHA-256 and size are taken from the program in place."""
import hashlib, sys
R = {"1204": (0x8C0B5A16, 0x8C0B5A60, 0x8C014A00), "1205": (0x8C0B5296, 0x8C0B52E0, 0x8C014A00),
     "454": (0x8C017084, 0x8C017164, 0x8C1409E4), "989": (0x8C016C78, 0x8C016D58, 0x8C141424),
     "757": (0x8C05D700, 0x8C05D7B4, 0x8C046114), "758": (0x8C05D700, 0x8C05D7B4, 0x8C046114),
     "759": (0x8C05CFE0, 0x8C05D094, 0x8C045B94)}
out = []
for l in open(sys.argv[1]):
    k, p = l.rstrip("\n").split("\t"); b = open(p, "rb").read(); load, slot, target = R[k.split("-")[0]]
    out.append("    {%du,{%s},0x%08xu,0x%08xu,0x%08xu,0x%08xu,0x8cf90000u,0x00047000u}" % (
        len(b), ",".join("0x%02x" % x for x in hashlib.sha256(b).digest()), load, load + 2, slot, target))
print("#define KUI_VMU_NATIVE_HEAP_TEST_ARENA_PLAN \\\n" + ", \\\n".join(out))
