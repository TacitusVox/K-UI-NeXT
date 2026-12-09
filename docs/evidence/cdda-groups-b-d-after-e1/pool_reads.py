#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""B/D after E1 study: which PC-relative loads read each halfword of a range (the island proof's question), by kind
(L: MOV.L, A: MOVA, W: MOV.W) and source offset. Offsets only, never the halfwords' values.
usage: python3 -I pool_reads.py FILE LOAD_HEX START END"""
import sys
path, load, start, end = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3]), int(sys.argv[4])
p = open(path, 'rb').read()
def u16(a): return p[a] | p[a+1] << 8
reads = {}
for at in range(max(0, start - 2048) & ~1, min(len(p) - 1, end + 2048), 2):
    op = u16(at)
    if (op & 0xf000) == 0xd000 or (op & 0xff00) == 0xc700:
        t = ((load + at + 4) & ~3) + 4 * (op & 255) - load; k = 'L' if (op & 0xf000) == 0xd000 else 'A'
    elif (op & 0xf000) == 0x9000:
        t = at + 4 + 2 * (op & 255); k = 'W'
    else: continue
    if start <= t < end: reads.setdefault(t, []).append('%s from %d' % (k, at))
for a in range(start, end, 2): print(a, ', '.join(reads.get(a, [])) or '-')
