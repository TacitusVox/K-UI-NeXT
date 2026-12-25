# SPDX-License-Identifier: GPL-3.0-only
# A small SH-4 disassembler for host reading (little endian). dis(img, pc) -> text.
# img: object with .h16(addr), .h32(addr), .base, .size. Prints addresses and values only.
import struct

def s8(x): return x - 256 if x & 0x80 else x
def s12(x): return x - 4096 if x & 0x800 else x

class Image:
    def __init__(self, data, base=0x8c010000):
        self.d = data; self.base = base; self.size = len(data); self.end = base + len(data)
    def inside(self, a, n=1):
        o = (a & 0x1fffffff) - (self.base & 0x1fffffff)
        return 0 <= o and o + n <= self.size
    def off(self, a): return (a & 0x1fffffff) - (self.base & 0x1fffffff)
    def h16(self, a):
        return struct.unpack_from('<H', self.d, self.off(a))[0] if self.inside(a, 2) else None
    def h32(self, a):
        return struct.unpack_from('<I', self.d, self.off(a))[0] if self.inside(a, 4) else None

def dis(img, pc):
    op = img.h16(pc)
    if op is None: return '??'
    n = (op >> 8) & 15; m = (op >> 4) & 15; i = op & 0xff; d4 = op & 15; top = op >> 12
    R = lambda k: 'r%d' % k
    FR = lambda k: 'fr%d' % k
    if top == 0x0:
        lo = op & 15; mid = (op >> 4) & 15
        if op == 0x0009: return 'nop'
        if op == 0x000b: return 'rts'
        if op == 0x0008: return 'clrt'
        if op == 0x0018: return 'sett'
        if op == 0x0019: return 'div0u'
        if op == 0x0028: return 'clrmac'
        if op == 0x0038: return 'ldtlb'
        if op == 0x0048: return 'clrs'
        if op == 0x0058: return 'sets'
        if op == 0x001b: return 'sleep'
        if op == 0x002b: return 'rte'
        if lo == 2:
            names = {0: 'sr', 1: 'gbr', 2: 'vbr', 3: 'ssr', 4: 'spc', 8: 'r0_bank', 9: 'r1_bank', 10: 'r2_bank', 11: 'r3_bank',
                     12: 'r4_bank', 13: 'r5_bank', 14: 'r6_bank', 15: 'r7_bank'}
            return 'stc %s,%s' % (names.get(mid, '?%d' % mid), R(n))
        if lo == 3:
            names = {0: 'bsrf', 2: 'braf', 8: 'pref', 9: 'ocbi', 10: 'ocbp', 11: 'ocbwb', 12: 'movca.l r0,@'}
            if mid == 0: return 'bsrf %s' % R(n)
            if mid == 2: return 'braf %s' % R(n)
            if mid == 8: return 'pref @%s' % R(n)
            if mid == 9: return 'ocbi @%s' % R(n)
            if mid == 10: return 'ocbp @%s' % R(n)
            if mid == 11: return 'ocbwb @%s' % R(n)
            if mid == 12: return 'movca.l r0,@%s' % R(n)
        if lo == 4: return 'mov.b %s,@(r0,%s)' % (R(m), R(n))
        if lo == 5: return 'mov.w %s,@(r0,%s)' % (R(m), R(n))
        if lo == 6: return 'mov.l %s,@(r0,%s)' % (R(m), R(n))
        if lo == 7: return 'mul.l %s,%s' % (R(m), R(n))
        if lo == 0xa:
            names = {0: 'mach', 1: 'macl', 2: 'pr', 3: 'sgr', 5: 'fpul', 6: 'fpscr', 15: 'dbr'}
            return 'sts %s,%s' % (names.get(mid, '?%d' % mid), R(n))
        if lo == 0xc: return 'mov.b @(r0,%s),%s' % (R(m), R(n))
        if lo == 0xd: return 'mov.w @(r0,%s),%s' % (R(m), R(n))
        if lo == 0xe: return 'mov.l @(r0,%s),%s' % (R(m), R(n))
        if lo == 0xf: return 'mac.l @%s+,@%s+' % (R(m), R(n))
        if op & 0xf0ff == 0x0029: return 'movt %s' % R(n)
        return '.word 0x%04x' % op
    if top == 0x1: return 'mov.l %s,@(%d,%s)' % (R(m), d4 * 4, R(n))
    if top == 0x2:
        names = {0: 'mov.b %s,@%s', 1: 'mov.w %s,@%s', 2: 'mov.l %s,@%s', 4: 'mov.b %s,@-%s', 5: 'mov.w %s,@-%s',
                 6: 'mov.l %s,@-%s', 7: 'div0s %s,%s', 8: 'tst %s,%s', 9: 'and %s,%s', 10: 'xor %s,%s', 11: 'or %s,%s',
                 12: 'cmp/str %s,%s', 13: 'xtrct %s,%s', 14: 'mulu.w %s,%s', 15: 'muls.w %s,%s'}
        if d4 in names: return names[d4] % (R(m), R(n))
        return '.word 0x%04x' % op
    if top == 0x3:
        names = {0: 'cmp/eq', 2: 'cmp/hs', 3: 'cmp/ge', 4: 'div1', 5: 'dmulu.l', 6: 'cmp/hi', 7: 'cmp/gt', 8: 'sub',
                 10: 'subc', 11: 'subv', 12: 'add', 13: 'dmuls.l', 14: 'addc', 15: 'addv'}
        if d4 in names: return '%s %s,%s' % (names[d4], R(m), R(n))
        return '.word 0x%04x' % op
    if top == 0x4:
        lo8 = op & 0xff
        simple = {0x00: 'shll', 0x01: 'shlr', 0x04: 'rotl', 0x05: 'rotr', 0x08: 'shll2', 0x09: 'shlr2', 0x10: 'dt',
                  0x11: 'cmp/pz', 0x15: 'cmp/pl', 0x18: 'shll8', 0x19: 'shlr8', 0x20: 'shal', 0x21: 'shar', 0x24: 'rotcl',
                  0x25: 'rotcr', 0x28: 'shll16', 0x29: 'shlr16'}
        if lo8 in simple: return '%s %s' % (simple[lo8], R(n))
        if lo8 == 0x0b: return 'jsr @%s' % R(n)
        if lo8 == 0x2b: return 'jmp @%s' % R(n)
        if lo8 == 0x1b: return 'tas.b @%s' % R(n)
        stsl = {0x02: 'mach', 0x12: 'macl', 0x22: 'pr', 0x52: 'fpul', 0x62: 'fpscr', 0x32: 'sgr', 0xf2: 'dbr'}
        if lo8 in stsl: return 'sts.l %s,@-%s' % (stsl[lo8], R(n))
        ldsl = {0x06: 'mach', 0x16: 'macl', 0x26: 'pr', 0x56: 'fpul', 0x66: 'fpscr', 0xf6: 'dbr'}
        if lo8 in ldsl: return 'lds.l @%s+,%s' % (R(n), ldsl[lo8])
        lds = {0x0a: 'mach', 0x1a: 'macl', 0x2a: 'pr', 0x5a: 'fpul', 0x6a: 'fpscr', 0xfa: 'dbr'}
        if lo8 in lds: return 'lds %s,%s' % (R(n), lds[lo8])
        stcl = {0x03: 'sr', 0x13: 'gbr', 0x23: 'vbr', 0x33: 'ssr', 0x43: 'spc'}
        if lo8 in stcl: return 'stc.l %s,@-%s' % (stcl[lo8], R(n))
        if lo8 & 0x8f == 0x83: return 'stc.l r%d_bank,@-%s' % ((lo8 >> 4) & 7, R(n))
        ldcl = {0x07: 'sr', 0x17: 'gbr', 0x27: 'vbr', 0x37: 'ssr', 0x47: 'spc'}
        if lo8 in ldcl: return 'ldc.l @%s+,%s' % (R(n), ldcl[lo8])
        if lo8 & 0x8f == 0x87: return 'ldc.l @%s+,r%d_bank' % (R(n), (lo8 >> 4) & 7)
        ldc = {0x0e: 'sr', 0x1e: 'gbr', 0x2e: 'vbr', 0x3e: 'ssr', 0x4e: 'spc'}
        if lo8 in ldc: return 'ldc %s,%s' % (R(n), ldc[lo8])
        if lo8 & 0x8f == 0x8e: return 'ldc %s,r%d_bank' % (R(n), (lo8 >> 4) & 7)
        if d4 == 0xc: return 'shad %s,%s' % (R(m), R(n))
        if d4 == 0xd: return 'shld %s,%s' % (R(m), R(n))
        if d4 == 0xf: return 'mac.w @%s+,@%s+' % (R(m), R(n))
        return '.word 0x%04x' % op
    if top == 0x5: return 'mov.l @(%d,%s),%s' % (d4 * 4, R(m), R(n))
    if top == 0x6:
        names = {0: 'mov.b @%s,%s', 1: 'mov.w @%s,%s', 2: 'mov.l @%s,%s', 3: 'mov %s,%s', 4: 'mov.b @%s+,%s',
                 5: 'mov.w @%s+,%s', 6: 'mov.l @%s+,%s', 7: 'not %s,%s', 8: 'swap.b %s,%s', 9: 'swap.w %s,%s',
                 10: 'negc %s,%s', 11: 'neg %s,%s', 12: 'extu.b %s,%s', 13: 'extu.w %s,%s', 14: 'exts.b %s,%s',
                 15: 'exts.w %s,%s'}
        return names[d4] % (R(m), R(n))
    if top == 0x7: return 'add #%d,%s' % (s8(i), R(n))
    if top == 0x8:
        sub = n
        if sub == 0: return 'mov.b r0,@(%d,%s)' % (d4, R(m))
        if sub == 1: return 'mov.w r0,@(%d,%s)' % (d4 * 2, R(m))
        if sub == 4: return 'mov.b @(%d,%s),r0' % (d4, R(m))
        if sub == 5: return 'mov.w @(%d,%s),r0' % (d4 * 2, R(m))
        if sub == 8: return 'cmp/eq #%d,r0' % s8(i)
        t = pc + 4 + s8(i) * 2
        if sub == 9: return 'bt 0x%08x' % t
        if sub == 0xb: return 'bf 0x%08x' % t
        if sub == 0xd: return 'bt/s 0x%08x' % t
        if sub == 0xf: return 'bf/s 0x%08x' % t
        return '.word 0x%04x' % op
    if top == 0x9:
        a = pc + 4 + i * 2; v = img.h16(a)
        return 'mov.w @(0x%08x),%s ; =0x%s' % (a, R(n), ('%04x' % v) if v is not None else '?')
    if top == 0xa: return 'bra 0x%08x' % (pc + 4 + s12(op & 0xfff) * 2)
    if top == 0xb: return 'bsr 0x%08x' % (pc + 4 + s12(op & 0xfff) * 2)
    if top == 0xc:
        sub = n
        if sub == 0: return 'mov.b r0,@(%d,gbr)' % i
        if sub == 1: return 'mov.w r0,@(%d,gbr)' % (i * 2)
        if sub == 2: return 'mov.l r0,@(%d,gbr)' % (i * 4)
        if sub == 3: return 'trapa #%d' % i
        if sub == 4: return 'mov.b @(%d,gbr),r0' % i
        if sub == 5: return 'mov.w @(%d,gbr),r0' % (i * 2)
        if sub == 6: return 'mov.l @(%d,gbr),r0' % (i * 4)
        if sub == 7: return 'mova @(0x%08x),r0' % ((pc & ~3) + 4 + i * 4)
        if sub == 8: return 'tst #%d,r0' % i
        if sub == 9: return 'and #%d,r0' % i
        if sub == 0xa: return 'xor #%d,r0' % i
        if sub == 0xb: return 'or #%d,r0' % i
        if sub == 0xc: return 'tst.b #%d,@(r0,gbr)' % i
        if sub == 0xd: return 'and.b #%d,@(r0,gbr)' % i
        if sub == 0xe: return 'xor.b #%d,@(r0,gbr)' % i
        if sub == 0xf: return 'or.b #%d,@(r0,gbr)' % i
    if top == 0xd:
        a = (pc & ~3) + 4 + i * 4; v = img.h32(a)
        return 'mov.l @(0x%08x),%s ; =0x%s' % (a, R(n), ('%08x' % v) if v is not None else '?')
    if top == 0xe: return 'mov #%d,%s' % (s8(i), R(n))
    if top == 0xf:
        names = {0: 'fadd', 1: 'fsub', 2: 'fmul', 3: 'fdiv', 4: 'fcmp/eq', 5: 'fcmp/gt'}
        if d4 in names: return '%s fr%d,fr%d' % (names[d4], m, n)
        if d4 == 6: return 'fmov.s @(r0,r%d),fr%d' % (m, n)
        if d4 == 7: return 'fmov.s fr%d,@(r0,r%d)' % (m, n)
        if d4 == 8: return 'fmov.s @r%d,fr%d' % (m, n)
        if d4 == 9: return 'fmov.s @r%d+,fr%d' % (m, n)
        if d4 == 0xa: return 'fmov.s fr%d,@r%d' % (m, n)
        if d4 == 0xb: return 'fmov.s fr%d,@-r%d' % (m, n)
        if d4 == 0xc: return 'fmov fr%d,fr%d' % (m, n)
        if d4 == 0xe: return 'fmac fr0,fr%d,fr%d' % (m, n)
        if d4 == 0xd:
            fn = {0: 'fsts fpul,fr%d', 1: 'flds fr%d,fpul', 2: 'float fpul,fr%d', 3: 'ftrc fr%d,fpul', 4: 'fneg fr%d',
                  5: 'fabs fr%d', 6: 'fsqrt fr%d', 7: 'fsrra fr%d', 8: 'fldi0 fr%d', 9: 'fldi1 fr%d', 10: 'fcnvsd fpul,dr%d',
                  11: 'fcnvds dr%d,fpul', 14: 'fipr fv,fv(%d)'}
            if m in fn: return fn[m] % n
            if op & 0xf3ff == 0xf1fd: return 'ftrv xmtrx,fv%d' % ((n >> 2) * 4)
            if op == 0xfbfd: return 'frchg'
            if op == 0xf3fd: return 'fschg'
            if op & 0xf1ff == 0xf0fd: return 'fsca fpul,dr%d' % n
        return '.word 0x%04x' % op
    return '.word 0x%04x' % op

def branch_target(img, pc):
    """Target of a PC-relative branch/call at pc, or None."""
    op = img.h16(pc)
    if op is None: return None
    top = op >> 12
    if top in (0xa, 0xb): return pc + 4 + s12(op & 0xfff) * 2
    if top == 0x8 and ((op >> 8) & 15) in (9, 0xb, 0xd, 0xf): return pc + 4 + s8(op & 0xff) * 2
    return None

def lit_addr(pc, op):
    top = op >> 12
    if top == 0xd: return (pc & ~3) + 4 + (op & 0xff) * 4
    if top == 0x9: return pc + 4 + (op & 0xff) * 2
    if top == 0xc and ((op >> 8) & 15) == 7: return (pc & ~3) + 4 + (op & 0xff) * 4
    return None

def listing(img, a, b):
    out = []
    pc = a
    while pc < b:
        op = img.h16(pc)
        out.append('%08x: %04x  %s' % (pc, op if op is not None else 0, dis(img, pc)))
        pc += 2
    return '\n'.join(out)

if __name__ == '__main__':
    import sys
    data = open(sys.argv[1], 'rb').read()
    img = Image(data)
    a = int(sys.argv[2], 16); b = int(sys.argv[3], 16)
    print(listing(img, a, b))
