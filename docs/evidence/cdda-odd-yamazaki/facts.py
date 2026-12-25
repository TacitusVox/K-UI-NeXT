#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Yamazaki (Japan): the pool beside a lease, the proposed row, and the map slots.

usage: python3 -I facts.py CORPUS > facts.txt
The owner's program is read in place. Addresses, sizes and values of named literals only.
"""
import struct
import sys
import zlib

BASE = 0x8C010000
G = sys.argv[1] + '/games/473-HDR-0050-YAMAZAKI/'
b = open(G + '1ST_READ.BIN', 'rb').read()
ip = open(G + 'IP.BIN', 'rb').read()
half = lambda a: struct.unpack_from('<H', b, a - BASE)[0]
word = lambda a: struct.unpack_from('<I', b, a - BASE)[0]
END = BASE + len(b)


def loads(lit):
    """The mov.l instructions whose displacement names LIT (anywhere, data included)."""
    return [a for a in range(max(BASE, lit - 1024 & ~1), lit, 2)
            if half(a) >> 12 == 0xD and (a & ~3) + 4 + 4 * (half(a) & 255) == lit]


print('1ST_READ.BIN %d bytes, CRC-32 %08X; IP product %r version %r areas %r' % (
    len(b), zlib.crc32(b), ip[0x40:0x4A].decode().strip(), ip[0x4A:0x50].decode().strip(), ip[0x30:0x38].decode().strip()))

print('\n== The pool and a lease (TAIL32: a request takes ceil(n / 32) + 1 units from the end of the free block)')
POOL, TOP = 0x8C93D9A0, 0x8D000000
units = (TOP - POOL) // 32
req = [(0x86040 + 0x26040 + 3 * 64) * 4 + 0x160, 0x2000, word(0x8C012180), 0x6000]
need = lambda n: (n + 31) // 32 + 1
print('pool %08X..%08X, %d units; requests %s' % (POOL, TOP, units, ' '.join('%X' % r for r in req)))


def run(lease, third):
    free = units - (need(lease) if lease else 0)
    out = []
    for i, r in enumerate(req):
        r = third if i == 2 else r
        n = need(r)
        if n <= free:
            free -= n
            out.append('%X at %08X' % (r, TOP - (TOP - POOL) + 32 * ((need(lease) if lease else 0) + free) + 32))
        else:
            out.append('%X gets 0, %d bytes short' % (r, 32 * (n - free)))
    print('lease %05X, request 3 = %X: %s; %d units (%d bytes) left' % (lease, third, '; '.join(out), free, 32 * free))


for lease in (0, 0x47000, 0x37000):
    run(lease, req[2])
run(0x47000, 0x3C0000)
run(0x47000, 0x3D0000)
spare = units - sum(need(r) for r in req)
print('largest lease with every request whole: %d bytes' % (32 * (spare - 1)))
print('smallest cut of request 3 for lease 47000: %d bytes; for lease 37000: %d bytes' % (
    32 * (need(0x47000) - spare), 32 * (need(0x37000) - spare)))

print('\n== The row')
for lit in (0x8C012180, 0x8C01218C):
    same = [BASE + i for i in range(0, len(b) - 3, 4) if word(BASE + i) == word(lit)]
    print('literal %08X = %08X, halfwords at file %06X %04X and %06X %04X; loaded at %s; words of that value %d' % (
        lit, word(lit), lit - BASE, half(lit), lit + 2 - BASE, half(lit + 2), ' '.join('%08X' % a for a in loads(lit)), len(same)))
near = {'lease taken (record)': 0x8C013760, 'pool initializer': 0x8C06DA50, 'allocate body': 0x8C06DB32}
for k, a in near.items():
    print('distance from the edit to %s %08X: %d bytes' % (k, a, a - 0x8C012182))

print('\n== The work area')
print('models\' points at most 10000 (hex), 32 bytes each: %X bytes; asked today %X; asked with the row 3C0000; margin %d bytes' % (
    0x10000 * 32, req[2], 0x3C0000 - 0x10000 * 32))

print('\n== Map slots (tracks + pieces)')
print('99 tracks, one piece each at least: %d; the owner\'s card, 107 pieces: %d; standard map 160; long map 224; pieces left with the long map: %d'
      % (99 + 99, 99 + 107, 224 - 99 - 107))
