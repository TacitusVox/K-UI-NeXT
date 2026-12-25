# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds, round 1 spec: a host-only copy of the accepted CD music reader with bit 26 added to its
published word (KUIXRL01 at payload 0x150, word 0xF80003FF -> 0xFC0003FF), so K-UI's launch check can be run as it
would be with a reader that publishes bit 26. The copy is never packaged or run on a console; only K-UI's harness
reads its word and lease.
usage: module_bit26.py ACCEPTED.kui OUT.kui"""
import struct, sys
d = bytearray(open(sys.argv[1], 'rb').read())
at = 64 + 0x150
assert d[at:at + 8] == b'KUIXRL01', d[at:at + 8]
w = struct.unpack_from('<I', d, at + 12)[0]
assert w == 0xF80003FF, hex(w)
struct.pack_into('<I', d, at + 12, w | 0x04000000)
open(sys.argv[2], 'wb').write(d)
print('word %08x -> %08x' % (w, w | 0x04000000))
