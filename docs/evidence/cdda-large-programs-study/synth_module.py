# SPDX-License-Identifier: GPL-3.0-only
"""A HOST-ONLY stand-in for the proposed reader: a copy of a delivered reader whose published word also says "direct
tail" (KUIXRL01 bit 19), as the proposed recipe's TOY_DIRECT_TAIL=1 makes it say, so that K-UI's own check can be run
with it before the reader is built. Its code is the delivered reader's: never put it on a card.
usage: python3 -I synth_module.py READER.kui OUT.kui"""
import struct, sys, zlib
b = bytearray(open(sys.argv[1], 'rb').read()); pay = 64
assert b[pay + 0x150:pay + 0x158] == b'KUIXRL01'
word, = struct.unpack_from('<I', b, pay + 0x15c); struct.pack_into('<I', b, pay + 0x15c, word | 0x00080000)
struct.pack_into('<I', b, 32, zlib.crc32(bytes(b[pay:])) & 0xffffffff)
open(sys.argv[2], 'wb').write(b)
print('published %08X -> %08X' % (word, word | 0x00080000))
