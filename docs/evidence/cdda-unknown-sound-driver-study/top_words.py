#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""top_words.py NAME LOW HIGH : every constant of a program that names an address from LOW up to and with HIGH in main memory,
in any of its mirrors, and the instructions that load it: whole words, and 16-bit constants moved up by 16 bits. For Guilty
Gear X with 0CE39000 0D000000 this is the list of all code that can name the top of memory. (B2_CORPUS as in prog.py)"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from prog import P
p, low, high = P(sys.argv[1]), int(sys.argv[2], 16), int(sys.argv[3], 16)
for i in range(0, len(p.b) - 3, 4):
    v = p.r32(p.base + i)
    if v >> 28 in (0, 8, 10) and low <= v & 0x1FFFFFFF <= high:
        l = p.loads(p.base + i)
        if l:
            print("word %08X = %08X, loaded at %s" % (p.base + i, v, " ".join("%08X" % x for x in l)))
seen = set()
for a in range(p.base, p.end - 9, 2):
    w = p.r16(a)
    if w >> 12 == 9:
        l = a + 4 + 2 * (w & 255)
        if l + 2 <= p.end and low >> 16 <= p.r16(l) & 0x1FFF <= high >> 16 and p.r16(l) >> 12 in (0, 8, 10):
            r = w >> 8 & 15
            if any(p.r16(x) == (0x4028 | r << 8) for x in range(a + 2, min(a + 24, p.end - 1), 2)):
                print("half %04X shifted up by 16, loaded at %08X" % (p.r16(l), a))
