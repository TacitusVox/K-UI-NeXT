# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds, round 2 spec: compare two programs' code windows instruction by instruction, a PC-relative
load (Dnxx/9nxx) compared by opcode and register, and with --values also by the literal's value; branches compared
by opcode only. Prints the first difference or 'same N'. Read in place.
usage: python3 -I shape.py [--values] PROGRAM_A START_A PROGRAM_B START_B COUNT"""
import sys, struct
def words(path, start, count):
    d = open(path, 'rb').read(); b = 0x8c010000; out = []
    for i in range(count):
        pc = start + 2 * i; op = struct.unpack_from('<H', d, pc - b)[0]
        if op >> 12 == 0xd:
            a = (pc & ~3) + 4 + (op & 0xff) * 4; out.append(('L', op & 0xff00, struct.unpack_from('<I', d, a - b)[0]))
        elif op >> 12 == 0x9:
            a = pc + 4 + (op & 0xff) * 2; out.append(('W', op & 0xff00, struct.unpack_from('<H', d, a - b)[0]))
        elif op >> 12 in (0xa, 0xb) or op >> 8 in (0x89, 0x8b, 0x8d, 0x8f): out.append(('B', op & 0xff00 if op >> 12 not in (0xa, 0xb) else op & 0xf000))
        else: out.append(('O', op))
    return out
values = sys.argv[1] == '--values'
if values: del sys.argv[1]
def key(w): return w if values or w[0] not in 'LW' else w[:2]
a = words(sys.argv[1], int(sys.argv[2], 16), int(sys.argv[5])); b = words(sys.argv[3], int(sys.argv[4], 16), int(sys.argv[5]))
diff = [i for i in range(len(a)) if key(a[i]) != key(b[i])]
print('same %d' % len(a) if not diff else 'differ at %s' % ' '.join('%d:%s/%s' % (i, a[i], b[i]) for i in diff[:8]))
