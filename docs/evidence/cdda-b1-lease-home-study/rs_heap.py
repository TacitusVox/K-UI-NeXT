#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""B1 lease-home study: Rogue Spear's RELEASE.BIN heap, from its own code.
usage: python3 -I rs_heap.py RELEASE.BIN
Reads the file in place. Prints the size, CRC-32 and SHA-256, then, by
address only: every MOV.L load of the heap's state words (begin, break,
end), of the break routine (sbrk), and of the two words that hold the
low-memory handlers it calls when the break would pass the end. No game
bytes are printed."""
import hashlib, struct, sys, zlib
BASE = 0x8C010000
b = open(sys.argv[1], 'rb').read()
print('size %d crc32 %08X sha256 %s' % (len(b), zlib.crc32(b) & 0xFFFFFFFF, hashlib.sha256(b).hexdigest()))
def loads():
    for o in range(0, len(b) - 1, 2):
        op = b[o] | b[o + 1] << 8
        if op & 0xF000 == 0xD000:
            pc = BASE + o; la = ((pc + 4) & ~3) + 4 * (op & 0xFF); lo = la - BASE
            if 0 <= lo <= len(b) - 4:
                yield pc, struct.unpack_from('<I', b, lo)[0]
L = list(loads())
names = {0x8C379CE0: 'begin', 0x8C379CE8: 'break', 0x8C379CF0: 'limit', 0x8C379CF8: 'end',
         0x8C379D00: 'size', 0x8C22900C: 'heap init', 0x8C228F20: 'sbrk', 0x8C217BD8: 'low-memory call',
         0x8C378EA0: 'handler word 1', 0x8C378EA8: 'handler word 2'}
for v, name in names.items():
    at = [pc for pc, val in L if val == v]
    print('%-16s %08X loaded at %d places: %s' % (name, v, len(at), ' '.join('%08X' % p for p in at)))
