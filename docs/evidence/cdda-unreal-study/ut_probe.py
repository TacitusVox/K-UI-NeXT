#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Unreal Tournament study (docs/cdda-unreal-study.md): reads the owner's UTDC.BIN privately and prints
addresses, words and short strings only. No game bytes are written anywhere.
usage: python3 -I ut_probe.py UTDC.BIN"""
import hashlib, struct, sys
d = open(sys.argv[1], 'rb').read(); B = 0x8c010000
w = lambda a: struct.unpack_from('<I', d, a - B)[0]
h = lambda a: struct.unpack_from('<H', d, a - B)[0]
s = lambda a: d[a - B:d.index(b'\0', a - B)].decode('latin-1')
print('UTDC.BIN', len(d), 'bytes, sha256', hashlib.sha256(d).hexdigest())
print('loads at %08x, ends %08x' % (B, B + len(d)))

def lits(v): return [B + i for i in range(0, len(d) - 3, 4) if struct.unpack_from('<I', d, i)[0] == v]
def movl(slot):  # halfwords that decode as mov.l @(disp,PC),rn of this slot
    out = []
    for i in range(0, len(d) - 1, 2):
        op = struct.unpack_from('<H', d, i)[0]
        if (op & 0xf000) == 0xd000 and (((B + i + 4) & ~3) + 4 * (op & 255)) == slot: out.append(B + i)
    return out
def bsr_to(t):
    out = []
    for i in range(0, len(d) - 1, 2):
        op = struct.unpack_from('<H', d, i)[0]
        if (op & 0xf000) == 0xb000:
            disp = op & 0xfff; disp -= 0x1000 if disp & 0x800 else 0
            if B + i + 4 + 2 * disp == t: out.append(B + i)
    return out

INIT = 0x8c0163fc
print('\nTAIL32 initializer %08x: literal slots %s' % (INIT, ' '.join('%08x' % a for a in lits(INIT))))
for slot in lits(INIT):
    print(' slot %08x: halfwords that load it: %s' % (slot, ' '.join('%08x' % a for a in movl(slot))))
    print('  word at slot-4 (%08x) = %08x; its low halfword %04x' % (slot - 4, w(slot - 4), h(slot - 4)))
print('pool expression literals: [8c0513ac] = %08x, end constant 0cfdd000 at %s' % (w(0x8c0513ac),
      ' '.join('%08x' % a for a in lits(0x0cfdd000))))
for t in (0x8c05b040, 0x8c05b1e0, 0x8c058b00, 0x8c05b240):
    print('%08x: bsr from %s; literal copies %s' % (t, ' '.join('%08x' % a for a in bsr_to(t)) or '-',
          ' '.join('%08x' % a for a in lits(t)) or '-'))
print('\nstrings')
for a in (0x8c1fa5cc, 0x8c20df78, 0x8c215068, 0x8c214a09):
    print(' %08x %r' % (a, s(a)))
