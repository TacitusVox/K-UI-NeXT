# SPDX-License-Identifier: GPL-3.0-only
# Find what refers to an address in a program read in place: 4-aligned
# literal words equal to it (and the PC-relative loads that use each), and
# bsr/bra targets. Prints addresses only.
# usage: python3 -I refs.py <corpus> <206|207> <addr> [<addr> ...]
import sys, os, struct
C, k = sys.argv[1], int(sys.argv[2])
D = {206: '206-T8120D-50-DAVE-MIRRA-FREESTYLE-BMX', 207: '207-T-8120N-DAVE-MIRRA-FREESTYLE-BMX'}[k]
b = open(os.path.join(C, 'games', D, '1ST_READ.BIN'), 'rb').read()
LOAD = 0x8c010000
n = len(b)
def s12(x): return x - 4096 if x & 0x800 else x
for a in sys.argv[3:]:
    a = int(a, 16)
    lits = [LOAD + o for o in range(0, n - 3, 4) if struct.unpack_from('<I', b, o)[0] in (a, a | 0x20000000)]
    loads = []
    for o in range(0, n - 1, 2):
        op = struct.unpack_from('<H', b, o)[0]
        if op >> 12 == 0xd:
            t = ((LOAD + o) & ~3) + 4 + (op & 0xff) * 4
            if t in lits: loads.append((LOAD + o, (op >> 8) & 15))
    brs = []
    for o in range(0, n - 1, 2):
        op = struct.unpack_from('<H', b, o)[0]
        if op >> 12 in (0xa, 0xb):
            t = LOAD + o + 4 + 2 * s12(op & 0xfff)
            if t == a: brs.append(('bsr' if op >> 12 == 0xb else 'bra', LOAD + o))
    print('%08X: literal words %s; loads %s; branches %s' % (a, ' '.join('%08X' % x for x in lits),
          ' '.join('%08X->r%d' % x for x in loads), ' '.join('%s@%08X' % x for x in brs)))
