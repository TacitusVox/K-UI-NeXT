# SPDX-License-Identifier: GPL-3.0-only
"""F-1's later kinds, round 2b amendment: round 3's module_bits.py for the new base. A host-only copy of A1's CD music
reader 75805fbde542 (word 0xFF8003FF, KUIXRL01 at payload 0x150) with more bits in its published word, so K-UI's
launch check can be run as it would be with a reader that publishes them: 0x00400000 for this round's bit 22 (word
0xFFC003FF). The copy is never packaged or run on a console; K-UI's harness reads only its word and lease.
usage: module_bits_a1.py A1.kui OR_MASK_HEX OUT.kui"""
import struct, sys
d = bytearray(open(sys.argv[1], 'rb').read())
at = 64 + 0x150
assert d[at:at + 8] == b'KUIXRL01', d[at:at + 8]
w = struct.unpack_from('<I', d, at + 12)[0]
assert w == 0xFF8003FF, hex(w)
new = w | int(sys.argv[2], 16)
struct.pack_into('<I', d, at + 12, new)
open(sys.argv[3], 'wb').write(d)
print('word %08x -> %08x' % (w, new))
