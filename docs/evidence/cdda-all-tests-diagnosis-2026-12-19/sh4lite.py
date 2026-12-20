# SPDX-License-Identifier: GPL-3.0-only
# A few SH-4 decodes for host reading (little endian), written for this
# diagnosis. It prints addresses, values and short mnemonics only; it never
# prints program bytes in bulk. Programs are read in place.
import hashlib
import struct
import zlib


class Image:
    def __init__(self, path, base=0x8C010000):
        with open(path, 'rb') as f:
            self.d = f.read()
        self.base = base
        self.size = len(self.d)
        self.sha256 = hashlib.sha256(self.d).hexdigest()
        self.crc32 = zlib.crc32(self.d) & 0xFFFFFFFF

    def off(self, a):
        return (a & 0x1FFFFFFF) - (self.base & 0x1FFFFFFF)

    def h16(self, a):
        return struct.unpack_from('<H', self.d, self.off(a))[0]

    def h32(self, a):
        return struct.unpack_from('<I', self.d, self.off(a))[0]

    def u8(self, a):
        return self.d[self.off(a)]

    def words_equal(self, value):
        out = []
        for i in range(0, self.size - 3, 4):
            if struct.unpack_from('<I', self.d, i)[0] == value:
                out.append(self.base + i)
        return out


def s8(x):
    return x - 256 if x & 0x80 else x


def s12(x):
    return x - 4096 if x & 0x800 else x


def dis(img, pc):
    """Short mnemonic for the opcodes this diagnosis reads."""
    op = img.h16(pc)
    n = (op >> 8) & 15
    m = (op >> 4) & 15
    top = op >> 12
    if op == 0x0009:
        return 'nop'
    if op == 0x000B:
        return 'rts'
    fixed = {0x0008: 'clrt', 0x0018: 'sett', 0x0019: 'div0u', 0x0028: 'clrmac'}
    if op in fixed:
        return fixed[op]
    if top == 0x0:
        low = op & 0xFF
        regs0 = {0x02: 'stc sr,r%d', 0x12: 'stc gbr,r%d', 0x22: 'stc vbr,r%d',
                 0x0A: 'sts mach,r%d', 0x1A: 'sts macl,r%d', 0x2A: 'sts pr,r%d',
                 0x23: 'braf r%d', 0x03: 'bsrf r%d'}
        if low in regs0:
            return regs0[low] % n
        k = op & 15
        idx = {4: 'mov.b r%d,@(r0,r%d)', 5: 'mov.w r%d,@(r0,r%d)', 6: 'mov.l r%d,@(r0,r%d)',
               7: 'mul.l r%d,r%d'}
        if k in idx:
            return idx[k] % (m, n)
        ld = {0xC: 'mov.b @(r0,r%d),r%d', 0xD: 'mov.w @(r0,r%d),r%d', 0xE: 'mov.l @(r0,r%d),r%d'}
        if k in ld:
            return ld[k] % (m, n)
    if top == 0xD:
        lit = ((pc + 4) & ~3) + (op & 0xFF) * 4
        return 'mov.l @(%08x),r%d  ; %08x' % (lit, n, img.h32(lit))
    if top == 0x9:
        lit = pc + 4 + (op & 0xFF) * 2
        return 'mov.w @(%08x),r%d  ; %04x' % (lit, n, img.h16(lit))
    if top == 0xE:
        return 'mov #%d,r%d' % (s8(op & 0xFF), n)
    if top == 0x4 and (op & 0xFF) == 0x0B:
        return 'jsr @r%d' % n
    if top == 0x4 and (op & 0xFF) == 0x2B:
        return 'jmp @r%d' % n
    if top == 0x4:
        low = op & 0xFF
        one = {0x00: 'shll', 0x01: 'shlr', 0x08: 'shll2', 0x09: 'shlr2', 0x18: 'shll8',
               0x19: 'shlr8', 0x28: 'shll16', 0x29: 'shlr16', 0x10: 'dt', 0x11: 'cmp/pz',
               0x15: 'cmp/pl', 0x20: 'shal', 0x21: 'shar'}
        if low in one:
            return '%s r%d' % (one[low], n)
        two = {0x22: 'sts.l pr,@-r%d', 0x26: 'lds.l @r%d+,pr', 0x0E: 'ldc r%d,sr',
               0x1E: 'ldc r%d,gbr', 0x2E: 'ldc r%d,vbr'}
        if low in two:
            return two[low] % n
        if (op & 15) == 0xC:
            return 'shad r%d,r%d' % (m, n)
        if (op & 15) == 0xD:
            return 'shld r%d,r%d' % (m, n)
    if top == 0xA:
        return 'bra %08x' % (pc + 4 + s12(op & 0xFFF) * 2)
    if top == 0xB:
        return 'bsr %08x' % (pc + 4 + s12(op & 0xFFF) * 2)
    if top == 0x8:
        k = (op >> 8) & 15
        t = pc + 4 + s8(op & 0xFF) * 2
        names = {0x9: 'bt', 0xB: 'bf', 0xD: 'bt/s', 0xF: 'bf/s'}
        if k in names:
            return '%s %08x' % (names[k], t)
        if k == 0x8:
            return 'cmp/eq #%d,r0' % s8(op & 0xFF)
        if k == 0x4:
            return 'mov.b @(%d,r%d),r0' % (op & 15, m)
        if k == 0x5:
            return 'mov.w @(%d,r%d),r0' % ((op & 15) * 2, m)
        if k == 0x0:
            return 'mov.b r0,@(%d,r%d)' % (op & 15, m)
        if k == 0x1:
            return 'mov.w r0,@(%d,r%d)' % ((op & 15) * 2, m)
    if top == 0xC:
        k = (op >> 8) & 15
        names = {0x8: 'tst', 0x9: 'and', 0xA: 'xor', 0xB: 'or'}
        if k in names:
            return '%s #%d,r0' % (names[k], op & 0xFF)
        if k == 0x7:
            return 'mova @(%08x),r0' % (((pc + 4) & ~3) + (op & 0xFF) * 4)
    if top == 0x3:
        low = op & 15
        names = {0: 'cmp/eq', 2: 'cmp/hs', 3: 'cmp/ge', 4: 'div1', 5: 'dmulu.l', 6: 'cmp/hi',
                 7: 'cmp/gt', 8: 'sub', 0xA: 'subc', 0xC: 'add', 0xD: 'dmuls.l', 0xE: 'addc'}
        if low in names:
            return '%s r%d,r%d' % (names[low], m, n)
    if top == 0x7:
        return 'add #%d,r%d' % (s8(op & 0xFF), n)
    if top == 0x6:
        low = op & 15
        names = {0: 'mov.b @r%d,r%d', 1: 'mov.w @r%d,r%d', 2: 'mov.l @r%d,r%d', 3: 'mov r%d,r%d',
                 4: 'mov.b @r%d+,r%d', 5: 'mov.w @r%d+,r%d', 6: 'mov.l @r%d+,r%d', 7: 'not r%d,r%d',
                 8: 'swap.b r%d,r%d', 9: 'swap.w r%d,r%d', 0xA: 'negc r%d,r%d', 0xB: 'neg r%d,r%d',
                 0xC: 'extu.b r%d,r%d', 0xD: 'extu.w r%d,r%d', 0xE: 'exts.b r%d,r%d',
                 0xF: 'exts.w r%d,r%d'}
        return names[low] % (m, n)
    if top == 0x2:
        low = op & 15
        names = {0: 'mov.b r%d,@r%d', 1: 'mov.w r%d,@r%d', 2: 'mov.l r%d,@r%d',
                 4: 'mov.b r%d,@-r%d', 5: 'mov.w r%d,@-r%d', 6: 'mov.l r%d,@-r%d',
                 8: 'tst r%d,r%d', 9: 'and r%d,r%d', 0xA: 'xor r%d,r%d', 0xB: 'or r%d,r%d',
                 0xC: 'cmp/str r%d,r%d'}
        if low in names:
            return names[low] % (m, n)
    if top == 0x5:
        return 'mov.l @(%d,r%d),r%d' % ((op & 15) * 4, m, n)
    if top == 0x1:
        return 'mov.l r%d,@(%d,r%d)' % (m, (op & 15) * 4, n)
    return '.word %04x' % op


def listing(img, begin, end):
    lines = []
    pc = begin
    while pc < end:
        lines.append('  %08x: %s' % (pc, dis(img, pc)))
        pc += 2
    return lines


def calls(img, begin, end):
    """JSR targets with the literal last loaded into the register, and BSR."""
    regs = {}
    out = []
    pc = begin
    while pc < end:
        op = img.h16(pc)
        top = op >> 12
        n = (op >> 8) & 15
        if top == 0xD:
            lit = ((pc + 4) & ~3) + (op & 0xFF) * 4
            regs[n] = img.h32(lit)
        elif top == 0x4 and (op & 0xFF) in (0x0B, 0x2B):
            out.append((pc, 'jsr' if (op & 0xFF) == 0x0B else 'jmp', regs.get(n)))
        elif top == 0xB:
            out.append((pc, 'bsr', pc + 4 + s12(op & 0xFFF) * 2))
        pc += 2
    return out
