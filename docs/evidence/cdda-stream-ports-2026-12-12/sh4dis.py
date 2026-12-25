# SPDX-License-Identifier: GPL-3.0-only
"""A small SH-4 decoder, enough to follow constants to a call site
(sweep.py). dis(d, pc, base) returns (text, info). info says what the
instruction does to the general registers, for the sweep:

  set (n, value)   rn gets a constant (an immediate, or a PC-relative load)
  copy (n, m)      rn = rm
  ext (n, m, low)  rn = rm extended (EXTU.B, EXTU.W, EXTS.B, EXTS.W)
  add (n, k)       rn += k;  addr (n, m)  rn += rm;  shl (n, k)  rn <<= k
  kill n           rn gets a value the sweep does not follow
  jsr/jmp/bsrf/braf n, bsr/bra/br target, rts

Every instruction that writes a general register in any other way is a
kill, floating-point moves with post-increment or pre-decrement included
(they change their address register). r15 is not followed.
"""
import struct
def s8(x): return x - 256 if x & 0x80 else x
def s12(x): return x - 4096 if x & 0x800 else x
def dis(d, pc, base=0x8c010000):
    o = pc - base
    op = struct.unpack_from('<H', d, o)[0]
    n = op >> 8 & 15; m = op >> 4 & 15; i = op & 0xff; top = op >> 12; low = op & 15
    def lit32(a):
        oo = a - base
        return struct.unpack_from('<I', d, oo)[0] if 0 <= oo <= len(d) - 4 else None
    def lit16(a):
        oo = a - base
        return struct.unpack_from('<h', d, oo)[0] if 0 <= oo <= len(d) - 2 else None
    if top == 0xe: return 'mov #%d,r%d' % (s8(i), n), {'set': (n, s8(i) & 0xffffffff)}
    if top == 0xd:
        a = (pc & ~3) + 4 + i * 4; v = lit32(a)
        return 'mov.l @(%08x),r%d ; =%s' % (a, n, '%08x' % v if v is not None else '?'), {'set': (n, v)}
    if top == 0x9:
        a = pc + 4 + i * 2; v = lit16(a)
        return 'mov.w @(%08x),r%d ; =%s' % (a, n, '%x' % (v & 0xffffffff) if v is not None else '?'), {'set': (n, (v & 0xffffffff) if v is not None else None)}
    if top == 0x7: return 'add #%d,r%d' % (s8(i), n), {'add': (n, s8(i))}
    if top == 0x6:
        names = {0: 'mov.b @r%d,r%d', 1: 'mov.w @r%d,r%d', 2: 'mov.l @r%d,r%d', 3: 'mov r%d,r%d', 4: 'mov.b @r%d+,r%d', 5: 'mov.w @r%d+,r%d', 6: 'mov.l @r%d+,r%d',
                 7: 'not r%d,r%d', 8: 'swap.b r%d,r%d', 9: 'swap.w r%d,r%d', 10: 'negc r%d,r%d', 11: 'neg r%d,r%d', 12: 'extu.b r%d,r%d', 13: 'extu.w r%d,r%d', 14: 'exts.b r%d,r%d', 15: 'exts.w r%d,r%d'}
        info = {'copy': (n, m)} if low == 3 else ({'ext': (n, m, low)} if low >= 12 else {'kill': n})
        if low in (4, 5, 6): info = {'kill': n, 'kill2': m}
        return names[low] % (m, n), info
    if top == 0x4:
        if i == 0x0b: return 'jsr @r%d' % n, {'jsr': n}
        if i == 0x2b: return 'jmp @r%d' % n, {'jmp': n}
        if i == 0x22: return 'sts.l pr,@-r15', {}
        if i == 0x26: return 'lds.l @r15+,pr', {}
        if i == 0x00: return 'shll r%d' % n, {'shl': (n, 1)}
        if i == 0x08: return 'shll2 r%d' % n, {'shl': (n, 2)}
        if i == 0x18: return 'shll8 r%d' % n, {'shl': (n, 8)}
        if i == 0x28: return 'shll16 r%d' % n, {'shl': (n, 16)}
        if i == 0x15: return 'cmp/pl r%d' % n, {}
        if i == 0x11: return 'cmp/pz r%d' % n, {}
        if i == 0x10: return 'dt r%d' % n, {'kill': n}
        if i == 0x5a: return 'lds r%d,fpul' % n, {}
        return 'op4 %04x' % op, {'kill': n}
    if top == 0x2:
        names = {0: 'mov.b r%d,@r%d', 1: 'mov.w r%d,@r%d', 2: 'mov.l r%d,@r%d', 4: 'mov.b r%d,@-r%d', 5: 'mov.w r%d,@-r%d', 6: 'mov.l r%d,@-r%d', 8: 'tst r%d,r%d', 9: 'and r%d,r%d', 10: 'xor r%d,r%d', 11: 'or r%d,r%d', 12: 'cmp/str r%d,r%d', 13: 'xtrct r%d,r%d', 14: 'mulu.w r%d,r%d', 15: 'muls.w r%d,r%d', 7: 'div0s r%d,r%d'}
        info = {'kill': n} if low in (9, 10, 11, 13) else {}
        if low in (4, 5, 6): info = {'kill': n} if n != 15 else {}
        return names.get(low, 'op2 %d %%d %%d' % low) % (m, n), info
    if top == 0x3:
        names = {0: 'cmp/eq', 2: 'cmp/hs', 3: 'cmp/ge', 4: 'div1', 5: 'dmulu.l', 6: 'cmp/hi', 7: 'cmp/gt', 8: 'sub', 10: 'subc', 11: 'subv', 12: 'add', 13: 'dmuls.l', 14: 'addc', 15: 'addv'}
        info = {'kill': n} if low in (4, 8, 10, 11, 14, 15) else ({'addr': (n, m)} if low == 12 else {})
        return '%s r%d,r%d' % (names.get(low, 'op3_%d' % low), m, n), info
    if top == 0x1: return 'mov.l r%d,@(%d,r%d)' % (m, low * 4, n), {}
    if top == 0x5: return 'mov.l @(%d,r%d),r%d' % (low * 4, m, n), {'kill': n}
    if top == 0x8:
        if n == 0x9: return 'bt %08x' % (pc + 4 + s8(i) * 2), {'br': pc + 4 + s8(i) * 2}
        if n == 0xb: return 'bf %08x' % (pc + 4 + s8(i) * 2), {'br': pc + 4 + s8(i) * 2}
        if n == 0xd: return 'bt.s %08x' % (pc + 4 + s8(i) * 2), {'br': pc + 4 + s8(i) * 2}
        if n == 0xf: return 'bf.s %08x' % (pc + 4 + s8(i) * 2), {'br': pc + 4 + s8(i) * 2}
        if n == 0x8: return 'cmp/eq #%d,r0' % s8(i), {}
        if n == 0x0: return 'mov.b r0,@(%d,r%d)' % (low, m), {}
        if n == 0x1: return 'mov.w r0,@(%d,r%d)' % (low * 2, m), {}
        if n == 0x4: return 'mov.b @(%d,r%d),r0' % (low, m), {'kill': 0}
        if n == 0x5: return 'mov.w @(%d,r%d),r0' % (low * 2, m), {'kill': 0}
        return 'op8 %04x' % op, {}
    if top == 0xa: return 'bra %08x' % (pc + 4 + s12(op & 0xfff) * 2), {'bra': pc + 4 + s12(op & 0xfff) * 2}
    if top == 0xb: return 'bsr %08x' % (pc + 4 + s12(op & 0xfff) * 2), {'bsr': pc + 4 + s12(op & 0xfff) * 2}
    if top == 0xc:
        sub = n
        if sub == 7: return 'mova @(%08x),r0' % ((pc & ~3) + 4 + i * 4), {'set': (0, (pc & ~3) + 4 + i * 4)}
        if sub == 8: return 'tst #%d,r0' % i, {}
        if sub == 9: return 'and #%d,r0' % i, {'kill': 0}
        if sub == 10: return 'xor #%d,r0' % i, {'kill': 0}
        if sub == 11: return 'or #%d,r0' % i, {'kill': 0}
        return 'opc %04x' % op, {'kill': 0}
    if top == 0x0:
        if op == 0x000b: return 'rts', {'rts': True}
        if op == 0x0009: return 'nop', {}
        if low == 0xc: return 'mov.b @(r0,r%d),r%d' % (m, n), {'kill': n}
        if low == 0xd: return 'mov.w @(r0,r%d),r%d' % (m, n), {'kill': n}
        if low == 0xe: return 'mov.l @(r0,r%d),r%d' % (m, n), {'kill': n}
        if low == 0x4: return 'mov.b r%d,@(r0,r%d)' % (m, n), {}
        if low == 0x5: return 'mov.w r%d,@(r0,r%d)' % (m, n), {}
        if low == 0x6: return 'mov.l r%d,@(r0,r%d)' % (m, n), {}
        if low == 0x7: return 'mul.l r%d,r%d' % (m, n), {}
        if i == 0x1a: return 'sts macl,r%d' % n, {'kill': n}
        if i == 0x0a: return 'sts mach,r%d' % n, {'kill': n}
        if i == 0x2a: return 'sts pr,r%d' % n, {'kill': n}
        if i == 0x29: return 'movt r%d' % n, {'kill': n}
        if i == 0x5a: return 'sts fpul,r%d' % n, {'kill': n}
        if i == 0x03: return 'bsrf r%d' % n, {'bsrf': n}
        if i == 0x23: return 'braf r%d' % n, {'braf': n}
        return 'op0 %04x' % op, {'kill': n}
    if top == 0xf:
        if low == 9: return 'fmov @r%d+,fr%d' % (m, n), {'kill': m}
        if low == 0xb: return 'fmov fr%d,@-r%d' % (m, n), ({'kill': n} if n != 15 else {})
        return 'fpu %04x' % op, {}
    return 'op %04x' % op, {}
