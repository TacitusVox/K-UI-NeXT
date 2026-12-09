#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""B/D after E1 study: who names a routine's entry. Aligned image words equal to the entry (any of the P0-P2 aliases)
and encoded BRA/BSR/BT/BF whose target is the entry; prints referencing offsets only (no bytes).
usage: python3 -I entry_refs.py FILE LOAD_HEX ENTRY_OFFSET"""
import sys
path, load, ent = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3])
p = open(path, 'rb').read()
def u16(a): return p[a] | p[a+1] << 8
def u32(a): return u16(a) | u16(a+2) << 16
target = (load + ent) & 0x1fffffff
words, branches = [], []
for at in range(0, len(p) - 1, 2):
    if not ((load + at) & 3) and at + 4 <= len(p):
        v = u32(at)
        if (v >> 29) in (0, 4, 5) and (v & 0x1fffffff) == target: words.append(at)
    op = u16(at); d = None
    if (op & 0xf000) in (0xa000, 0xb000): d = ((op & 4095) ^ 2048) - 2048
    elif (op & 0xff00) in (0x8900, 0x8b00, 0x8d00, 0x8f00): d = ((op & 255) ^ 128) - 128
    if d is not None and ((load + at + 4 + 2 * d) & 0x1fffffff) == target: branches.append(at)
print('entry %d: words at %s; branches at %s' % (ent, words, branches))
