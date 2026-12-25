# SPDX-License-Identifier: GPL-3.0-only
"""F-1's later kinds, round 3 spec: a host-only copy of the accepted CD music reader with more bits in its
published word (KUIXRL01 at payload 0x150; the accepted word is 0xF80003FF), so K-UI's launch check can be run as
it would be with a reader that publishes them: 0x04000000 for round 1's reader (bit 26, word 0xFC0003FF),
0x06000000 for a reader with this round's bit 25 as well (word 0xFE0003FF). The copy is never packaged or run on a
console; K-UI's harness reads only its word and lease.
usage: module_bits.py ACCEPTED.kui OR_MASK_HEX OUT.kui"""
import struct, sys
d = bytearray(open(sys.argv[1], 'rb').read())
at = 64 + 0x150
assert d[at:at + 8] == b'KUIXRL01', d[at:at + 8]
w = struct.unpack_from('<I', d, at + 12)[0]
assert w == 0xF80003FF, hex(w)
new = w | int(sys.argv[2], 16)
struct.pack_into('<I', d, at + 12, new)
open(sys.argv[3], 'wb').write(d)
print('word %08x -> %08x' % (w, new))
