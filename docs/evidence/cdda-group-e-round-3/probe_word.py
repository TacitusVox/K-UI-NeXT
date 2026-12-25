# SPDX-License-Identifier: GPL-3.0-only
# Group E round 3 study: a host-only probe file. A copy of a reader file with bits OR-ed into its published
# exit-rule word (the KUIXRL01 record's word at file offset 0x19C, checked against the expected value) and the
# header's payload CRC32 made to match, so K-UI's SDK check (real_route_prod.sh) answers as for a reader that
# publishes those bits. Never a deliverable: nothing else in the reader changes, so its stage does not do what the
# bits claim. usage: python3 -I probe_word.py IN.kui EXPECTED_WORD(hex) OR_BITS(hex) OUT.kui
import sys, zlib
src, want, bits, out = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3], 16), sys.argv[4]
q = bytearray(open(src, 'rb').read())
assert q[0x190:0x198] == b'KUIXRL01', 'no KUIXRL01 record at 0x190'
w = int.from_bytes(q[0x19c:0x1a0], 'little'); assert w == want, hex(w)
q[0x19c:0x1a0] = (w | bits).to_bytes(4, 'little')
q[32:36] = (zlib.crc32(bytes(q[64:])) & 0xffffffff).to_bytes(4, 'little')
open(out, 'wb').write(q)
print('word %08X -> %08X' % (w, w | bits))
