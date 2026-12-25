# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds, round 2 spec: a host-only copy of round 1's delivered CD music reader
(docs/evidence/cdda-f1-later-round-1/retail-native-cdda-005d600b1889.kui, published word 0xFC0003FF at payload
0x150) with more bits in that word, so K-UI's launch check can be run as it would be with a reader that publishes
them: 0x01000000 for this round's bit 24 (word 0xFD0003FF). The copy is never packaged or run on a console; K-UI's
harness reads only its word and lease.
usage: module_bit24.py ROUND1.kui OR_MASK_HEX OUT.kui"""
import struct, sys
d = bytearray(open(sys.argv[1], 'rb').read())
at = 64 + 0x150
assert d[at:at + 8] == b'KUIXRL01', d[at:at + 8]
w = struct.unpack_from('<I', d, at + 12)[0]
assert w == 0xFC0003FF, hex(w)
new = w | int(sys.argv[2], 16)
struct.pack_into('<I', d, at + 12, new)
open(sys.argv[3], 'wb').write(d)
print('word %08x -> %08x' % (w, new))
