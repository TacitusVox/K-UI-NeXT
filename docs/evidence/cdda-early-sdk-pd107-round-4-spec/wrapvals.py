# SPDX-License-Identifier: GPL-3.0-only
"""wrapvals.py: Godzilla Generations' start-up wrapper (pd 1.07 round 4 spec, 3.2): where its five words and
its table lie. Prints addresses and a count only, never program bytes.

usage: python3 -I wrapvals.py GAMES/502-HDR-0004-GODZILLA-GENERATIONS/1ST_READ.BIN
"""
import struct
import sys

p = open(sys.argv[1], 'rb').read()
base = 0x8c010000
start = 0x8c0355a0          # the wrapper's entry (census.txt)


def h16(a):
    return struct.unpack_from('<H', p, a - base)[0]


def h32(a):
    return struct.unpack_from('<I', p, a - base)[0]


def lit(at):
    op = h16(at)
    assert op >> 12 == 0xd
    return h32(((at + 4) & ~3) + 4 * (op & 255))


g = [lit(start + o) for o in (4, 10, 14, 18, 22)]
table = lit(start + 28)
count = h16(start + 26 + 4 + 2 * (h16(start + 26) & 255))
slot_at = ((start + 0x30 + 4) & ~3) + 4 * (h16(start + 0x30) & 255)
print('the five words', ' '.join('%08x' % x for x in g))
print('the table %08x to %08x (%#x entries of 8 bytes)' % (table, table + 8 * count, count))
print('the tail load reads the slot at %08x, which holds %08x' % (slot_at, lit(start + 0x30)))
