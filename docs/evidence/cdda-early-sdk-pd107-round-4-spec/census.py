#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""census.py: the pd 1.07 round 4 spec's census (3.2, 3.4): for named addresses in one program, the image
words that name each one and the PC-relative loads of it; for named ranges, the branches (BRA, BSR, BT, BF
and their /S forms) whose target lies in the range. A word's value is printed only when it is an address in
main RAM; code is not printed. Programs are read in place.
usage: python3 -I census.py 1ST_READ.BIN ADDR[,ADDR...] [LO-HI ...]   (hex, load address 8C010000)"""
import struct, sys
data = open(sys.argv[1], 'rb').read(); base = 0x8c010000; n = len(data)
h16 = lambda o: data[o] | data[o + 1] << 8
h32 = lambda o: struct.unpack_from('<I', data, o)[0]
phys = lambda a: a & 0x1fffffff
names = [int(x, 16) for x in sys.argv[2].split(',')]
ranges = [tuple(int(y, 16) for y in r.split('-')) for r in sys.argv[3:]]
print('image %08x to %08x (%d bytes)' % (base, base + n, n))
for a in names:
    words = ['%08x' % (base + o) for o in range(0, n - 3, 4) if phys(h32(o)) == phys(a) and (h32(o) >> 29) in (0, 4, 5)]
    loads = []
    for o in range(0, n - 1, 2):
        op = h16(o)
        if (op & 0xf000) == 0xd000 and phys(((base + o + 4) & ~3) + 4 * (op & 255)) == phys(a):
            loads.append('%08x->R%d' % (base + o, (op >> 8) & 15))
    inside = phys(base) <= phys(a) < phys(base) + n - 3
    v = h32(phys(a) - phys(base)) if inside else None
    value = 'outside the image' if v is None else ('%08x' % v if 0x0c000000 <= phys(v) < 0x0d000000 else '(not an address)')
    print('%08x: value %s; words naming it %s; PC-relative loads of it %s' % (a, value, words, loads))
for lo, hi in ranges:
    hits = []
    for o in range(0, n - 1, 2):
        op = h16(o); pc = base + o
        if (op >> 12) in (0xa, 0xb): d = ((op & 0xfff) ^ 0x800) - 0x800
        elif (op >> 8) in (0x89, 0x8b, 0x8d, 0x8f): d = (op & 0xff) - (0x100 if op & 0x80 else 0)
        else: continue
        t = pc + 4 + 2 * d
        if lo <= t < hi: hits.append('%08x -> %08x' % (pc, t))
    print('branches into %08x-%08x: %s' % (lo, hi, hits))
