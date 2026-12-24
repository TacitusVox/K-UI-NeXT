# SPDX-License-Identifier: GPL-3.0-only
"""A small SH-4 decoder for stack-depth work on a Dreamcast program.

Only what the stack study needs: control flow, writes to general
registers, the stack pointer's changes, and constants loaded from
PC-relative literals. Reads the program in place; holds no game bytes."""
import struct

BASE = 0x8C010000


def canon(a):
    """P1 form of a main-RAM address (0C/8C/AC aliases)."""
    return ((a & 0x1FFFFFFF) | 0x80000000) & 0xFFFFFFFF


class Image:
    def __init__(self, path, base=BASE):
        self.data = open(path, "rb").read()
        self.base = base
        self.end = base + len(self.data)

    def inside(self, a, n=2):
        a = canon(a)
        return self.base <= a and a + n <= self.end

    def h16(self, a):
        a = canon(a)
        if not self.inside(a, 2):
            return None
        return struct.unpack_from("<H", self.data, a - self.base)[0]

    def w32(self, a):
        a = canon(a)
        if not self.inside(a, 4):
            return None
        return struct.unpack_from("<I", self.data, a - self.base)[0]


def sx8(x):
    return x - 256 if x & 0x80 else x


def sx12(x):
    return x - 4096 if x & 0x800 else x


def sx16(x):
    return x - 65536 if x & 0x8000 else x


class Insn:
    __slots__ = ("pc", "op", "kind", "target", "reg", "delay", "writes",
                 "sp", "const", "copy", "arith", "fpush", "text")

    def __init__(self, pc, op):
        self.pc = pc
        self.op = op
        self.kind = "n"        # n, bra, bsr, bt, bf, bts, bfs, jmp, jsr, braf, bsrf, rts, rte, bad, trapa, sleep
        self.target = None     # PC-relative branch target
        self.reg = None        # register of jmp/jsr/braf/bsrf
        self.delay = False
        self.writes = ()       # general registers written (other than through sp/const/copy/arith)
        self.sp = None         # ("delta", d) | ("add", m) | ("sub", m) | ("mov", m) | ("other",)
        self.const = None      # (reg, value)
        self.copy = None       # (n, m): Rn = Rm
        self.arith = None      # (op, n, arg)
        self.fpush = 0         # +1 for an FPU push through r15, -1 for a pop
        self.text = ""


def decode(img, pc):
    op = img.h16(pc)
    if op is None:
        return None
    i = Insn(pc, op)
    hi, n, m, lo = op >> 12, (op >> 8) & 15, (op >> 4) & 15, op & 15

    def writes(*regs):
        i.writes = tuple(regs)

    def push(reg, size):
        if reg == 15:
            i.sp = ("delta", -size)
        else:
            i.arith = ("add", reg, -size)

    def pop(reg, size):
        if reg == 15:
            i.sp = ("delta", size)
        else:
            i.arith = ("add", reg, size)

    if hi == 0:
        if lo == 2:
            writes(n)
        elif lo == 3:
            if m == 0:
                i.kind, i.reg, i.delay = "bsrf", n, True
            elif m == 2:
                i.kind, i.reg, i.delay = "braf", n, True
            elif m in (8, 9, 10, 11, 12):
                pass
            else:
                i.kind = "bad"
        elif lo in (4, 5, 6, 7):
            if lo == 7:
                pass
            pass
        elif lo == 8:
            if op not in (0x0008, 0x0018, 0x0028, 0x0038, 0x0048, 0x0058):
                i.kind = "bad"
        elif lo == 9:
            if op in (0x0009, 0x0019):
                pass
            elif m == 2:
                writes(n)
            else:
                i.kind = "bad"
        elif lo == 0xA:
            if m in (0, 1, 2, 3, 5, 6, 15):
                writes(n)
            else:
                i.kind = "bad"
        elif lo == 0xB:
            if op == 0x000B:
                i.kind, i.delay = "rts", True
            elif op == 0x001B:
                i.kind = "sleep"
            elif op == 0x002B:
                i.kind, i.delay = "rte", True
            else:
                i.kind = "bad"
        elif lo in (0xC, 0xD, 0xE):
            writes(n)
        elif lo == 0xF:
            i.arith = ("macl", n, m)
        else:
            i.kind = "bad"
    elif hi == 1:
        pass
    elif hi == 2:
        if lo in (0, 1, 2):
            pass
        elif lo in (4, 5, 6):
            push(n, {4: 1, 5: 2, 6: 4}[lo])
        elif lo in (9, 0xA, 0xB, 0xD):
            writes(n)
        elif lo == 3:
            i.kind = "bad"
    elif hi == 3:
        if lo in (4, 8, 0xA, 0xB, 0xC, 0xE, 0xF):
            if n == 15:
                if lo == 0xC:
                    i.sp = ("add", m)
                elif lo == 8:
                    i.sp = ("sub", m)
                else:
                    i.sp = ("other",)
            elif lo == 0xC:
                i.arith = ("addr", n, m)
            elif lo == 8:
                i.arith = ("subr", n, m)
            else:
                writes(n)
        elif lo in (1, 9):
            i.kind = "bad"
    elif hi == 4:
        x = op & 0xFF
        if x in (0x00, 0x10, 0x20, 0x01, 0x21, 0x04, 0x24, 0x05, 0x25):
            if x == 0x00:
                i.arith = ("shl", n, 1)
            else:
                writes(n)
        elif x in (0x11, 0x15):
            pass
        elif lo == 2 and m in (0, 1, 2, 3, 5, 6, 15):
            push(n, 4)
        elif lo == 3 and (m <= 4 or m >= 8):
            push(n, 4)
        elif lo == 6 and m in (0, 1, 2, 5, 6, 15):
            pop(n, 4)
        elif lo == 7 and (m <= 4 or m >= 8):
            pop(n, 4)
        elif lo == 8 and m in (0, 1, 2):
            i.arith = ("shl", n, {0: 2, 1: 8, 2: 16}[m])
        elif lo == 9 and m in (0, 1, 2):
            writes(n)
        elif lo == 0xA and m in (0, 1, 2, 5, 6, 15):
            pass
        elif lo == 0xB and m == 0:
            i.kind, i.reg, i.delay = "jsr", n, True
        elif lo == 0xB and m == 1:
            pass
        elif lo == 0xB and m == 2:
            i.kind, i.reg, i.delay = "jmp", n, True
        elif lo in (0xC, 0xD):
            writes(n)
        elif lo == 0xE and (m <= 4 or m >= 8):
            pass
        elif lo == 0xF:
            i.arith = ("macw", n, m)
        else:
            i.kind = "bad"
    elif hi == 5:
        writes(n)
    elif hi == 6:
        if lo == 3:
            if n == 15:
                i.sp = ("mov", m)
            else:
                i.copy = (n, m)
        elif lo in (4, 5, 6):
            size = {4: 1, 5: 2, 6: 4}[lo]
            if m == 15 and n != 15:
                i.sp = ("delta", size)
                i.writes = (n,)
            elif n == 15:
                i.sp = ("other",)
            else:
                i.writes = (n,)
                if m != n:
                    i.arith = ("add", m, size)
        else:
            if n == 15:
                i.sp = ("other",)
            else:
                writes(n)
    elif hi == 7:
        if n == 15:
            i.sp = ("delta", sx8(op & 0xFF))
        else:
            i.arith = ("add", n, sx8(op & 0xFF))
    elif hi == 8:
        if n in (0, 1, 8):
            pass
        elif n in (4, 5):
            writes(0)
        elif n in (9, 0xB, 0xD, 0xF):
            i.kind = {9: "bt", 0xB: "bf", 0xD: "bts", 0xF: "bfs"}[n]
            i.target = canon(pc + 4 + sx8(op & 0xFF) * 2)
            i.delay = n in (0xD, 0xF)
        else:
            i.kind = "bad"
    elif hi == 9:
        v = img.h16(pc + 4 + (op & 0xFF) * 2)
        if v is None:
            writes(n)
        else:
            i.const = (n, sx16(v) & 0xFFFFFFFF)
        if n == 15:
            i.sp = ("set", i.const[1]) if i.const else ("other",)
            i.const = None
    elif hi in (0xA, 0xB):
        i.kind = "bra" if hi == 0xA else "bsr"
        i.target = canon(pc + 4 + sx12(op & 0xFFF) * 2)
        i.delay = True
    elif hi == 0xC:
        if n in (4, 5, 6, 9, 0xA, 0xB):
            writes(0)
        elif n == 7:
            i.const = (0, canon(((pc & ~3) + 4 + (op & 0xFF) * 4) & 0xFFFFFFFF))
        elif n == 3:
            i.kind = "trapa"
    elif hi == 0xD:
        v = img.w32(((pc & ~3) + 4 + (op & 0xFF) * 4))
        if v is None:
            writes(n)
        else:
            i.const = (n, v)
        if n == 15:
            i.sp = ("set", v) if v is not None else ("other",)
            i.const = None
    elif hi == 0xE:
        if n == 15:
            i.sp = ("set", sx8(op & 0xFF) & 0xFFFFFFFF)
        else:
            i.const = (n, sx8(op & 0xFF) & 0xFFFFFFFF)
    elif hi == 0xF:
        if lo == 9:          # fmov.s @Rm+,FRn
            if m == 15:
                i.sp = ("delta", 4)
                i.fpush = -1
            else:
                i.arith = ("add", m, 4)
        elif lo == 0xB:      # fmov.s FRm,@-Rn
            if n == 15:
                i.sp = ("delta", -4)
                i.fpush = 1
            else:
                i.arith = ("add", n, -4)
        elif lo == 0xF:
            i.kind = "bad"
    if 15 in i.writes:
        i.writes = tuple(r for r in i.writes if r != 15)
        i.sp = ("other",)
    return i
