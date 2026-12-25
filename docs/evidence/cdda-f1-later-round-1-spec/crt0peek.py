# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds, round 1 spec 3.2: a few SH-4 forms of a program's start-up code, from a start address, read in
place: PC-relative long loads (with the literal's value), jsr, jmp, rts, bsr, bra, bt, bf, bt/s, bf/s, the PR push and
pop and register moves. Other instructions are skipped, so the arithmetic between these forms is read by hand. For
reading a few dozen halfwords only; its output is short disassembly and is not kept here (the spec and the README
quote what was read). Never prints program bytes.
usage: crt0peek.py 1ST_READ.BIN START(hex) HALFWORDS
The reads behind 3.2: 1399 at 8c05ac60 (24) and 8c0965e0 (40); 1232 at 8c04d600 (24) and 8c04ea60 (60)."""
import struct, sys
path, start, count = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3])
LOAD = 0x8c010000
data = open(path, 'rb').read()
def h16(a): return struct.unpack_from('<H', data, a - LOAD)[0]
def h32(a): return struct.unpack_from('<I', data, a - LOAD)[0]
a = start
for _ in range(count):
    op = h16(a); n = (op >> 8) & 15; m = (op >> 4) & 15
    s = None
    if op & 0xf000 == 0xd000:
        lit = ((a + 4) & ~3) + 4 * (op & 255); s = 'mov.l @(%08x),r%d  = %08x' % (lit, n, h32(lit))
    elif op & 0xf0ff == 0x400b: s = 'jsr @r%d' % n
    elif op & 0xf0ff == 0x402b: s = 'jmp @r%d' % n
    elif op == 0x000b: s = 'rts'
    elif op & 0xf000 == 0xb000:
        d = op & 0xfff; d = d - 0x1000 if d & 0x800 else d; s = 'bsr %08x' % (a + 4 + 2 * d)
    elif op & 0xf000 == 0xa000:
        d = op & 0xfff; d = d - 0x1000 if d & 0x800 else d; s = 'bra %08x' % (a + 4 + 2 * d)
    elif op == 0x4f22: s = 'sts.l pr,@-r15'
    elif op == 0x4f26: s = 'lds.l @r15+,pr'
    elif op & 0xff00 in (0x8900, 0x8b00, 0x8d00, 0x8f00):
        d = op & 0xff; d = d - 0x100 if d & 0x80 else d
        s = {0x89: 'bt', 0x8b: 'bf', 0x8d: 'bt/s', 0x8f: 'bf/s'}[op >> 8] + ' %08x' % (a + 4 + 2 * d)
    elif op & 0xf00f == 0x6003: s = 'mov r%d,r%d' % (m, n)
    if s: print('%08x  %s' % (a, s))
    a += 2
