# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds round 1b, check 5 (docs/cdda-f1-later-round-1b-spec.md 5): the three programs' other routes.
Writes a host-only copy of the CD music reader (its lease and SDK proof record as delivered) carrying another
installed reader's published word (KUIXRL01; 0 where that reader publishes none), so the spec's route harness
(route_run.sh) runs K-UI's launch check as it would with that reader on the combined route. The copy is never
packaged or run on a console; the harness reads only its word and lease.
usage: python3 -I check5.py CD_MUSIC_READER.kui OTHER_READER.kui OUT.kui"""
import struct, sys
d = bytearray(open(sys.argv[1], 'rb').read())
other = open(sys.argv[2], 'rb').read()
at = 64 + 0x150
assert d[at:at + 8] == b'KUIXRL01', d[at:at + 8]
n = other.count(b'KUIXRL01')
assert n <= 1, n
word = struct.unpack_from('<I', other, other.index(b'KUIXRL01') + 12)[0] if n else 0
was = struct.unpack_from('<I', d, at + 12)[0]
struct.pack_into('<I', d, at + 12, word)
open(sys.argv[3], 'wb').write(d)
print('%s: word %08x (CD music reader %08x)' % (sys.argv[2].rsplit('/', 1)[-1], word, was))
