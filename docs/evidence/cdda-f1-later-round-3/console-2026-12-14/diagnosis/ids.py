# SPDX-License-Identifier: GPL-3.0-only
# Identify the two Dave Mirra programs read in place: size, CRC-32, SHA-256 of
# the file and of the prefix (the file less its zero tail). Prints digests only.
# usage: python3 -I ids.py <corpus>
import sys, os, hashlib, zlib
C = sys.argv[1]
P = {206: ('206-T8120D-50-DAVE-MIRRA-FREESTYLE-BMX', 3712448),
     207: ('207-T-8120N-DAVE-MIRRA-FREESTYLE-BMX', 3755200)}
for k, (d, pre) in P.items():
    b = open(os.path.join(C, 'games', d, '1ST_READ.BIN'), 'rb').read()
    print(k, len(b), '%08X' % (zlib.crc32(b) & 0xffffffff), hashlib.sha256(b).hexdigest(),
          'prefix', pre, hashlib.sha256(b[:pre]).hexdigest(),
          'tail zero to marker', all(x == 0 for x in b[pre:-4]), b[-4:].hex())
