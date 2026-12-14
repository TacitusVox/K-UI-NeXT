# SPDX-License-Identifier: GPL-3.0-only
# Print 32-bit little-endian words of a program read in place, by address.
# usage: python3 -I words.py <corpus> <206|207> <addr> [<addr> ...]
import sys, os, struct
C, k = sys.argv[1], int(sys.argv[2])
D = {206: '206-T8120D-50-DAVE-MIRRA-FREESTYLE-BMX', 207: '207-T-8120N-DAVE-MIRRA-FREESTYLE-BMX'}[k]
b = open(os.path.join(C, 'games', D, '1ST_READ.BIN'), 'rb').read()
for a in sys.argv[3:]:
    a = int(a, 16); o = a - 0x8c010000
    print('%08X %08X' % (a, struct.unpack_from('<I', b, o)[0]) if 0 <= o <= len(b) - 4 else '%08X outside the file' % a)
