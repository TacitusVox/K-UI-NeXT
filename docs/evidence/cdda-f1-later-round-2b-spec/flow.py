# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds, round 2b spec: two control-flow facts of a program loaded at 8C010000, read in place. Addresses
only. Run with python3 -I from outside the corpus folder.
  ret PROGRAM FUNC          the function's first RTS after FUNC, every BRA/BSR/BT/BF into the 0x20 bytes before it,
                            and each MOV #imm,R0 in that window (what the function returns on those paths)
  jsr PROGRAM START END N   every JSR @RN in [START, END), with its return address and delay-slot halfword
usage: python3 -I flow.py ret PROGRAM FUNC | python3 -I flow.py jsr PROGRAM START END N"""
import struct, sys
d = open(sys.argv[2], 'rb').read(); base = 0x8c010000
def h(a): return struct.unpack_from('<H', d, a - base)[0]
def target(pc, op):
    if op >> 12 in (0xa, 0xb):
        disp = op & 0xfff; disp -= 0x1000 if disp & 0x800 else 0
        return pc + 4 + 2 * disp, 'bra' if op >> 12 == 0xa else 'bsr'
    if op >> 8 in (0x89, 0x8b, 0x8d, 0x8f):
        disp = op & 0xff; disp -= 0x100 if disp & 0x80 else 0
        return pc + 4 + 2 * disp, {0x89: 'bt', 0x8b: 'bf', 0x8d: 'bt/s', 0x8f: 'bf/s'}[op >> 8]
    return None, None
if sys.argv[1] == 'ret':
    f = int(sys.argv[3], 16); a = f
    while h(a) != 0x000b: a += 2
    lo = a - 0x20
    print('function %08x: first rts at %08x; window %08x to %08x' % (f, a, lo, a))
    for x in range(lo, a, 2):
        op = h(x)
        if op >> 8 == 0xe0: print('  %08x mov #%d,r0' % (x, op & 0xff if op & 0x80 == 0 else (op & 0xff) - 256))
    for o in range(0, len(d) - 1, 2):
        pc = base + o; t, k = target(pc, h(pc))
        if t is not None and lo <= t <= a: print('  %s at %08x -> %08x' % (k, pc, t))
else:
    s, e, n = int(sys.argv[3], 16), int(sys.argv[4], 16), int(sys.argv[5])
    for x in range(s, e, 2):
        if h(x) == 0x400b | n << 8: print('jsr @r%d at %08x, delay %04x, return %08x' % (n, x, h(x + 2), x + 4))
