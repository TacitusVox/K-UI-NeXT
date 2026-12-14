# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds, round 2 spec: print SH-4 instructions of a program (loaded at 8C010000), read in place.
The decoder is the stream-ports study's sh4dis.py (path given as the first argument's directory).
usage: python3 -I dis.py SH4DIS_DIR PROGRAM START END   (hex addresses; END exclusive)
       python3 -I dis.py SH4DIS_DIR PROGRAM --refs VALUE   (PC-relative loads of VALUE and aligned words equal to it)"""
import sys, struct
sys.path.insert(0, sys.argv[1]); import sh4dis
d = open(sys.argv[2], 'rb').read(); base = 0x8c010000
if sys.argv[3] == '--refs':
    for v in (int(x, 16) for x in sys.argv[4:]):
        print('value %08x' % v)
        for o in range(0, len(d) - 3, 4):
            if struct.unpack_from('<I', d, o)[0] == v: print('  word at %08x' % (base + o))
        for o in range(0, len(d) - 1, 2):
            op = struct.unpack_from('<H', d, o)[0]
            if op >> 12 == 0xd:
                pc = base + o; a = (pc & ~3) + 4 + (op & 0xff) * 4
                if a - base <= len(d) - 4 and struct.unpack_from('<I', d, a - base)[0] == v:
                    print('  load at %08x into r%d (literal %08x)' % (pc, op >> 8 & 15, a))
    sys.exit(0)
a, e = int(sys.argv[3], 16), int(sys.argv[4], 16)
while a < e:
    op = struct.unpack_from('<H', d, a - base)[0]
    t, _ = sh4dis.dis(d, a, base)
    print('%08x  %04x  %s' % (a, op, t)); a += 2
