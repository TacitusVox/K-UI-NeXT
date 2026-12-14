# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds, round 2b spec: who reaches an address in a program loaded at 8C010000, read in place: aligned
words equal to it, PC-relative long loads of such a word (with the register), and BSR/BRA/BT/BF branches to it.
Addresses only. Run with python3 -I from outside the corpus folder.
usage: python3 -I refs.py PROGRAM ADDRESS..."""
import struct, sys
d = open(sys.argv[1], 'rb').read(); base = 0x8c010000
words = {}
for o in range(0, len(d) - 3, 4):
    words.setdefault(struct.unpack_from('<I', d, o)[0], []).append(base + o)
for v in (int(x, 16) for x in sys.argv[2:]):
    out = ['%08x:' % v]
    for w in words.get(v, []):
        out.append('word %08x' % w)
        for o in range(0, len(d) - 1, 2):
            op = struct.unpack_from('<H', d, o)[0]
            pc = base + o
            if op >> 12 == 0xd and ((pc + 4) & ~3) + 4 * (op & 0xff) == w:
                out.append('load %08x r%d' % (pc, op >> 8 & 15))
    for o in range(0, len(d) - 1, 2):
        op = struct.unpack_from('<H', d, o)[0]; pc = base + o
        if op >> 12 in (0xa, 0xb):
            disp = op & 0xfff; disp -= 0x1000 if disp & 0x800 else 0
            if pc + 4 + 2 * disp == v: out.append('%s %08x' % ('bra' if op >> 12 == 0xa else 'bsr', pc))
        elif op >> 8 in (0x89, 0x8b, 0x8d, 0x8f):
            disp = op & 0xff; disp -= 0x100 if disp & 0x80 else 0
            if pc + 4 + 2 * disp == v: out.append('%s %08x' % ({0x89: 'bt', 0x8b: 'bf', 0x8d: 'bt/s', 0x8f: 'bf/s'}[op >> 8], pc))
    print(' '.join(out))
