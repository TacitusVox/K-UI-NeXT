# SPDX-License-Identifier: GPL-3.0-only
"""bodyrefs.py: the pd 1.07 round 4 spec's 3.3, conditions 6 and 7 (the existing tail rule's conservative
tests, applied to Godzilla Generations' start-up wrapper): image words that name any address in the wrapper
(in any main-RAM alias, entry included), MOVA targets in it or at the allocator's slot, and PC-relative word
loads or branches that reach the slot. Prints addresses only, never program bytes.

usage: python3 -I bodyrefs.py GAMES/502-HDR-0004-GODZILLA-GENERATIONS/1ST_READ.BIN
"""
import struct
import sys

p = open(sys.argv[1], 'rb').read()
base, n = 0x8c010000, len(p)
lo, hi = 0x8c0355a0, 0x8c0355d6     # the wrapper: its entry to the end of R14's pop (census.txt)
slot = 0x8c03563c                   # syMalloc 1.01's slot (trace-refusals.txt)


def phys(a):
    return a & 0x1fffffff


words = []
for i in range(0, n - 3, 4):
    a = struct.unpack_from('<I', p, i)[0]
    if (a >> 29) in (0, 4, 5) and phys(lo) - 2 <= phys(a) < phys(hi):
        words.append('%08x names %08x' % (base + i, a))
mova, wslot, bslot = [], [], []
for i in range(0, n - 1, 2):
    op = p[i] | p[i + 1] << 8
    pc = base + i
    if op >> 8 == 0xc7:
        t = ((pc + 4) & ~3) + 4 * (op & 255)
        if lo - 2 <= t < hi or phys(t) == phys(slot):
            mova.append('%08x' % pc)
    if op >> 12 == 9 and 0 <= phys(pc + 4 + 2 * (op & 255)) - phys(slot) < 4:
        wslot.append('%08x' % pc)
    d = None
    if op >> 12 in (10, 11):
        d = ((op & 4095) ^ 2048) - 2048
    elif op >> 8 in (0x89, 0x8b, 0x8d, 0x8f):
        d = (op & 255) - 256 * ((op & 255) >> 7)
    if d is not None and 0 <= phys(pc + 4 + 2 * d) - phys(slot) < 4:
        bslot.append('%08x' % pc)
print('words naming the wrapper (entry included):', ', '.join(words) or 'none')
print('MOVA into the wrapper or at the slot:', ', '.join(mova) or 'none')
print('word loads (mov.w) reaching the slot:', ', '.join(wslot) or 'none')
print('branches reaching the slot:', ', '.join(bslot) or 'none')
