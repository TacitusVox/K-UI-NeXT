# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 2 spec: the TAIL32 allocator in each program and whether its whole body (initializer,
# allocator and release, 0x1D0 bytes from the initializer) is the same instruction for instruction as a reference
# program's. A PC-relative load compares by opcode and register (its literal is the program's own address); every
# other halfword compares exactly. Prints addresses and counts only, never program bytes: each differing
# halfword's offset, marked L where it lies in a literal that a PC-relative load (MOV.L, MOV.W or MOVA) in the
# window reads, in the program or in the reference.
# usage: python3 -I tail32.py REF_PROGRAM PROGRAM...
import sys
BASE = 0x8C010000
def h16(b, a): return b[a] | b[a + 1] << 8
def inits(b):
    out = []
    for a in range(0, len(b) - 0x1D0, 2):
        if (h16(b, a) == 0x2FE6 and h16(b, a + 2) == 0x6E53 and h16(b, a + 4) == 0x741F and
                h16(b, a + 6) & 0xFF00 == 0xD200 and h16(b, a + 8) & 0xFF00 == 0xD300 and h16(b, a + 10) == 0xE5E0):
            out.append(a)
    return out
def literals(b, a, n):
    out = set()
    for i in range(0, n, 2):
        pc = a + i; op = h16(b, pc)
        if (op & 0xF000) == 0xD000 or (op & 0xFF00) == 0xC700:
            at = ((pc + 4) & ~3) + 4 * (op & 0xFF); out.update((at - a, at - a + 2))
        elif (op & 0xF000) == 0x9000:
            out.add(pc + 4 + 2 * (op & 0xFF) - a)
    return out
def shape(b, a, n):
    s = []
    for i in range(0, n, 2):
        op = h16(b, a + i)
        s.append(op & 0xFF00 if (op & 0xF000) in (0xD000, 0x9000) or (op & 0xFF00) == 0xC700 else op)
    return s
progs = sys.argv[1:]
data = [open(p, 'rb').read() for p in progs]
ref = data[0]; ri = inits(ref)
assert len(ri) == 1, ri
rs = shape(ref, ri[0], 0x1D0); rlit = literals(ref, ri[0], 0x1D0)
print('reference initializer %08X' % (BASE + ri[0]))
for p, b in zip(progs[1:], data[1:]):
    f = inits(b)
    for a in f:
        s = shape(b, a, 0x1D0)
        diff = [i * 2 for i, (x, y) in enumerate(zip(rs, s)) if x != y]
        lit = literals(b, a, 0x1D0) | rlit
        print('%s initializer %08X allocate %08X release %08X differing halfwords %d (%d outside a literal)%s' % (
            p.split('/')[-2].split('-')[0], BASE + a, BASE + a + 0xE2, BASE + a + 0x1B0, len(diff),
            len([d for d in diff if d not in lit]),
            (' at +' + ' +'.join('%X%s' % (d, 'L' if d in lit else '') for d in diff)) if diff else ''))
    if not f: print('%s no TAIL32 initializer' % p.split('/')[-2].split('-')[0])
