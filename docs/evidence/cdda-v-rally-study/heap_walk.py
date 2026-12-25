#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Walk the game's own heap in a RAM image the start-up model wrote.

usage: heap_walk.py RAM.bin BASE_CELL SIZE_CELL PLACE_BEGIN PLACE_END

BASE_CELL and SIZE_CELL are the two words the game's hook routine fills
with its heap's base and size. The heap's own header has a flag at +11: the
list of blocks starts 32 bytes later once the first block was handed out. A
block's 32-byte header holds the address of the next header, of the one
before, and at +10 whether it is in use.
Prints addresses and sizes only.
"""
import struct
import sys

ram = open(sys.argv[1], "rb").read()
cell_base, cell_size, lo, hi = (int(x, 16) for x in sys.argv[2:6])


def w(a):
    return struct.unpack_from("<I", ram, a & 0xFFFFFF)[0]


base, size = w(cell_base), w(cell_size)
print("heap base %08X size %X, ends at %08X" % (base, size, base + size))
at = base + 32 if ram[(base & 0xFFFFFF) + 11] else base
used = free = blocks = largest = seen = 0
while at and seen < 100000:
    seen += 1
    nxt = w(at)
    if not nxt:
        print("last header at %08X (its next word is 0)" % at)
        break
    n, busy = nxt - at - 32, ram[(at & 0xFFFFFF) + 10]
    print("  block %08X  %8X bytes  %s" % (at + 32, n, "in use" if busy else "free"))
    blocks += 1
    if busy:
        used += n
    else:
        free += n
        largest = max(largest, n)
    at = nxt
print("blocks %d, in use %X, free %X, largest free %X" % (blocks, used, free, largest))
place = ram[lo & 0xFFFFFF:hi & 0xFFFFFF]
print("place %08X-%08X: %s" % (lo, hi, "all zero" if not any(place) else "holds data (%d bytes are not zero)" % sum(1 for x in place if x)))
