# SPDX-License-Identifier: GPL-3.0-only
"""A small SH-4 model that runs the linked test code: integer instructions,
both register banks, the debug unit's two channels as the SH7750 manual
(R01UH0456EJ0702, section 20) describes them, and the Maple chip's registers.
No caches, no timing. An instruction or address it does not know stops it."""
import struct
M = 0xFFFFFFFF
RB, BL, MD = 1 << 29, 1 << 28, 1 << 30
def s8(v): return v - 256 if v & 128 else v
def s12(v): return v - 4096 if v & 2048 else v
def s32(v): return v - (1 << 32) if v & 0x80000000 else v

class Stop(Exception): pass

class SH4:
    def __init__(self):
        self.ram = bytearray(1 << 24)
        self.r = [0] * 16; self.bank = [0] * 8          # bank: the one not in use
        self.sr = MD | BL | 0xF0; self.pc = 0
        self.pr = self.gbr = self.mach = self.macl = self.ssr = self.spc = self.sgr = self.dbr = self.vbr = 0
        self.ubc = {"bara": 0, "bamra": 0, "bbra": 0, "barb": 0, "bamrb": 0, "bbrb": 0, "brcr": 0}
        self.stbcr2 = 3; self.now = 0
        self.match = False; self.watching = None; self.handler = False
        self.before = None; self.stores = []; self.exceptions = 0
        self.native = {}                                 # address: python function
        self.rom = {}
    # registers -----------------------------------------------------------
    def set_sr(self, v):
        if (v ^ self.sr) & RB: self.r[:8], self.bank = self.bank, self.r[:8]
        self.sr = v & 0x700083F3
    def state(self):
        b = (self.bank, self.r[:8]) if self.sr & RB else (self.r[:8], self.bank)
        return (list(b[0]), list(b[1]), self.r[8:], self.pr, self.gbr, self.mach, self.macl)
    # memory --------------------------------------------------------------
    UBC = {0xFF200000: ("bara", 4), 0xFF200004: ("bamra", 1), 0xFF200008: ("bbra", 2), 0xFF20000C: ("barb", 4),
           0xFF200010: ("bamrb", 1), 0xFF200014: ("bbrb", 2), 0xFF200020: ("brcr", 2)}
    def touch(self, a):
        u = self.ubc
        mask = {0: 0, 4: 0x3FF, 5: 0x3FF}[u["bamra"] & 0xB | (4 if u["bamra"] & 4 else 0)] if u["bamra"] in (0, 4, 5) else 0xFFFFF
        if u["bbra"] == 0x2C and not ((a ^ u["bara"]) & M & ~mask) and not self.stbcr2 & 1: self.match = True
    def load(self, a, n):
        a &= M
        if a % n: raise Stop(f"misaligned load {a:08X} at {self.pc:08X}")
        self.touch(a)
        p = a & 0x1FFFFFFF
        if a < 0xE0000000 and 0x0C000000 <= p < 0x0D000000:
            o = p - 0x0C000000; return int.from_bytes(self.ram[o:o + n], "little")
        if a in self.UBC:
            name, size = self.UBC[a]
            if size != n: raise Stop(f"size of debug register {a:08X}")
            return self.ubc[name]
        if a == 0xFFC00010: return self.stbcr2
        if a >= 0xA0000000 and a < 0xA0200000: return self.rom_load(p, n)
        return self.device_load(a, n)
    def store(self, a, n, v):
        a &= M; v &= (1 << 8 * n) - 1
        if a % n: raise Stop(f"misaligned store {a:08X} at {self.pc:08X}")
        self.touch(a)
        if self.watching is not None: self.watching(a, n, v)
        p = a & 0x1FFFFFFF
        if a < 0xE0000000 and 0x0C000000 <= p < 0x0D000000:
            o = p - 0x0C000000; self.ram[o:o + n] = v.to_bytes(n, "little"); return
        if a in self.UBC:
            name, size = self.UBC[a]
            if size != n: raise Stop(f"size of debug register {a:08X}")
            self.ubc[name] = v; return
        if a == 0xFFC00010: self.stbcr2 = v; return
        self.device_store(a, n, v)
    def rom_load(self, p, n): raise Stop(f"ROM load {p:08X}")
    def device_load(self, a, n): raise Stop(f"load {a:08X} at {self.pc:08X}")
    def device_store(self, a, n, v): raise Stop(f"store {a:08X} at {self.pc:08X}")
    def w32(self, a): return struct.unpack_from("<I", self.ram, (a & 0x1FFFFFFF) - 0x0C000000)[0]
    def p32(self, a, v): struct.pack_into("<I", self.ram, (a & 0x1FFFFFFF) - 0x0C000000, v & M)
    def fetch(self, pc):
        p = pc & 0x1FFFFFFF
        if not 0x0C000000 <= p < 0x0D000000: raise Stop(f"fetch {pc:08X}")
        return self.ram[p - 0x0C000000] | self.ram[p - 0x0BFFFFFF] << 8
    # running -------------------------------------------------------------
    def debug_exception(self, spc):
        self.exceptions += 1
        if not self.ubc["brcr"] & 1: raise Stop("debug exception without DBR")
        self.before = (self.state(), self.sr, spc)
        self.spc, self.ssr, self.sgr = spc, self.sr, self.r[15]
        self.set_sr(self.sr | MD | RB | BL); self.pc = self.dbr; self.handler = True
    def step(self):
        pc = self.pc; u = self.ubc
        if u["bbrb"] == 0x14 and not (pc ^ u["barb"]) & ~0x3FF & M and not self.stbcr2 & 1:
            u["brcr"] |= 0x4000
            if not self.sr & BL: return self.debug_exception(pc)
        if pc in self.native:
            self.native[pc](self); return
        self.now += 1; self.match = False
        target = self.execute(self.fetch(pc), pc)
        self.pc = (pc + 2) & M if target is None else target
        if self.match:
            u["brcr"] |= 0x8000
            if not self.sr & BL: self.debug_exception(self.pc)
        self.tick()
    def tick(self): pass
    def slot(self, pc):
        """The instruction after a jump. Its own jump would be illegal."""
        self.now += 1
        if self.execute(self.fetch(pc + 2), pc + 2, True) is not None: raise Stop("jump in a slot")
    def execute(self, op, pc, slot=False):
        r = self.r; n = op >> 8 & 15; m = op >> 4 & 15; d = op & 15; i = op & 255; top = op >> 12
        T = lambda v: self.__setattr__("sr", self.sr & ~1 | (1 if v else 0))
        t = self.sr & 1
        if slot and (top in (10, 11) or op in (0x000B, 0x002B) or op & 0xF0FF in (0x400B, 0x402B, 0x0003, 0x0023) or op & 0xF900 == 0x8900):
            raise Stop("illegal slot")
        if top == 14: r[n] = s8(i) & M; return
        if top == 7: r[n] = r[n] + s8(i) & M; return
        if top == 13: r[n] = self.load((pc & ~3) + 4 + i * 4, 4); return
        if top == 9:
            v = self.load(pc + 4 + i * 2, 2); r[n] = (v - 65536 if v & 32768 else v) & M; return
        if top == 1: self.store(r[n] + d * 4, 4, r[m]); return
        if top == 5: r[n] = self.load(r[m] + d * 4, 4); return
        if top == 2:
            if d < 3: self.store(r[n], 1 << d, r[m]); return
            if 4 <= d < 7:
                v = r[m]; a = r[n] - (1 << d - 4) & M; self.store(a, 1 << d - 4, v); r[n] = a; return
            if d == 8: T(not r[n] & r[m]); return
            if d == 9: r[n] &= r[m]; return
            if d == 10: r[n] ^= r[m]; return
            if d == 11: r[n] |= r[m]; return
            if d == 13: r[n] = (r[m] << 16 | r[n] >> 16) & M; return
            if d == 14: self.macl = (r[n] & 65535) * (r[m] & 65535); return
            if d == 15:
                a, b = r[n] & 65535, r[m] & 65535
                self.macl = (a - 65536 * (a >> 15)) * (b - 65536 * (b >> 15)) & M; return
            if d == 7: q, mm = r[n] >> 31, r[m] >> 31; self.sr = self.sr & ~0x301 | q << 8 | mm << 9 | (q ^ mm); return
        if top == 3:
            if d == 0: T(r[n] == r[m]); return
            if d == 2: T(r[n] >= r[m]); return
            if d == 3: T(s32(r[n]) >= s32(r[m])); return
            if d == 6: T(r[n] > r[m]); return
            if d == 7: T(s32(r[n]) > s32(r[m])); return
            if d == 8: r[n] = r[n] - r[m] & M; return
            if d == 10: v = r[n] - r[m] - t; r[n] = v & M; T(v < 0); return
            if d == 12: r[n] = r[n] + r[m] & M; return
            if d == 14: v = r[n] + r[m] + t; r[n] = v & M; T(v > M); return
            if d == 5: v = r[n] * r[m]; self.macl, self.mach = v & M, v >> 32; return
            if d == 13: v = s32(r[n]) * s32(r[m]); self.macl, self.mach = v & M, v >> 32 & M; return
            if d == 4:
                q, mm = self.sr >> 8 & 1, self.sr >> 9 & 1; old = q; q = r[n] >> 31
                v = (r[n] << 1 | t) & M
                if old == mm: w = v - r[m]; c = w < 0
                else: w = v + r[m]; c = w > M
                r[n] = w & M; q = q ^ mm ^ c
                self.sr = self.sr & ~0x101 | q << 8 | (1 if q == mm else 0); return
        if top == 6:
            if d < 3 or 4 <= d < 7:
                z = 1 << (d & 3); a = r[m]; v = self.load(a, z)
                if z < 4 and v >> 8 * z - 1: v = v - (1 << 8 * z) & M
                if d >= 4: r[m] = a + z & M
                r[n] = v; return
            v = r[m]
            if d == 3: r[n] = v
            elif d == 7: r[n] = ~v & M
            elif d == 8: r[n] = v & 0xFFFF0000 | (v & 255) << 8 | v >> 8 & 255
            elif d == 9: r[n] = (v << 16 | v >> 16) & M
            elif d == 10: w = -v - t; r[n] = w & M; T(w < 0)
            elif d == 11: r[n] = -v & M
            elif d == 12: r[n] = v & 255
            elif d == 13: r[n] = v & 65535
            elif d == 14: r[n] = s8(v & 255) & M
            else: r[n] = ((v & 65535) - (65536 if v & 32768 else 0)) & M
            return
        if top == 8:
            if n in (0, 1): self.store(r[m] + (d << n), 1 << n, r[0]); return
            if n in (4, 5):
                z = 1 << n - 4; v = self.load(r[m] + d * z, z); r[0] = (v - (1 << 8 * z) if v >> 8 * z - 1 else v) & M; return
            if n == 8: T(r[0] == s8(i) & M); return
            if n in (9, 11, 13, 15):
                want = n in (9, 13); to = pc + 4 + s8(i) * 2 & M
                if n >= 13: self.slot(pc); return to if bool(t) == want else pc + 4
                return to if bool(t) == want else None
        if top in (10, 11):
            to = pc + 4 + s12(op & 4095) * 2 & M
            if top == 11: self.pr = pc + 4
            self.slot(pc); return to
        if top == 12:
            if n < 3: self.store(self.gbr + (i << n), 1 << n, r[0]); return
            if 4 <= n < 7:
                z = 1 << n - 4; v = self.load(self.gbr + i * z, z); r[0] = (v - (1 << 8 * z) if z < 4 and v >> 8 * z - 1 else v) & M; return
            if n == 7: r[0] = (pc & ~3) + 4 + i * 4 & M; return
            if n == 8: T(not r[0] & i); return
            if n == 9: r[0] &= i; return
            if n == 10: r[0] ^= i; return
            if n == 11: r[0] |= i; return
        if top == 0:
            if 4 <= d < 7: self.store(r[n] + r[0], 1 << d - 4, r[m]); return
            if 12 <= d < 15:
                z = 1 << d - 12; v = self.load(r[m] + r[0], z); r[n] = (v - (1 << 8 * z) if z < 4 and v >> 8 * z - 1 else v) & M; return
            if d == 7: self.macl = r[n] * r[m] & M; return
            if op == 0x0009: return
            if op == 0x000B: to = self.pr; self.slot(pc); return to
            if op == 0x0008: T(0); return
            if op == 0x0018: T(1); return
            if op == 0x0019: self.sr &= ~0x301; return
            if op == 0x0028: self.mach = self.macl = 0; return
            if op == 0x002B:
                to, sr = self.spc, self.ssr; self.slot(pc); self.set_sr(sr)
                if self.handler:
                    self.handler = False; was, was_sr, was_pc = self.before
                    if (self.state(), self.sr, to) != (was, was_sr, was_pc): raise Stop("the game's registers were not kept")
                return to
            k = op & 0xFF
            if k == 0x23: to = pc + 4 + r[n] & M; self.slot(pc); return to
            if k == 0x29: r[n] = t; return
            if k == 0x02: r[n] = self.sr; return
            if k == 0x12: r[n] = self.gbr; return
            if k == 0x22: r[n] = self.vbr; return
            if k == 0x32: r[n] = self.ssr; return
            if k == 0x42: r[n] = self.spc; return
            if k == 0x3A: r[n] = self.sgr; return
            if k == 0xFA: r[n] = self.dbr; return
            if k & 0x8F == 0x82: r[n] = self.bank[m & 7]; return
            if k == 0x0A: r[n] = self.mach; return
            if k == 0x1A: r[n] = self.macl; return
            if k == 0x2A: r[n] = self.pr; return
            if k in (0x83, 0x93, 0xA3, 0xB3): return        # pref, ocbi, ocbp, ocbwb
        if top == 4:
            k = op & 0xFF; v = r[n]
            if k in (0x00, 0x20): r[n] = v << 1 & M; T(v >> 31); return
            if k == 0x01: r[n] = v >> 1; T(v & 1); return
            if k == 0x21: r[n] = v >> 1 | v & 0x80000000; T(v & 1); return
            if k == 0x04: r[n] = (v << 1 | v >> 31) & M; T(v >> 31); return
            if k == 0x05: r[n] = (v >> 1 | v << 31) & M; T(v & 1); return
            if k == 0x24: r[n] = (v << 1 | t) & M; T(v >> 31); return
            if k == 0x25: r[n] = v >> 1 | t << 31; T(v & 1); return
            if k in (0x08, 0x18, 0x28): r[n] = v << {0x08: 2, 0x18: 8, 0x28: 16}[k] & M; return
            if k in (0x09, 0x19, 0x29): r[n] = v >> {0x09: 2, 0x19: 8, 0x29: 16}[k]; return
            if k == 0x10: r[n] = v - 1 & M; T(r[n] == 0); return
            if k == 0x11: T(not v >> 31); return
            if k == 0x15: T(s32(v) > 0); return
            if d in (12, 13):
                c = s32(r[m])
                if c >= 0: r[n] = v << (c & 31) & M
                elif c & 31: r[n] = (v >> 32 - (c & 31)) if d == 13 else (s32(v) >> 32 - (c & 31)) & M
                else: r[n] = 0 if d == 13 or not v >> 31 else M
                return
            if k == 0x0B: self.pr = pc + 4; self.slot(pc); return v
            if k == 0x2B: self.slot(pc); return v
            push = {0x22: "pr", 0x02: "mach", 0x12: "macl", 0x03: "sr", 0x13: "gbr", 0x23: "vbr", 0x33: "ssr", 0x43: "spc", 0x32: "sgr", 0xF2: "dbr"}
            pop = {0x26: "pr", 0x06: "mach", 0x16: "macl", 0x17: "gbr", 0x37: "ssr", 0x47: "spc", 0xF6: "dbr"}
            put = {0x2A: "pr", 0x0A: "mach", 0x1A: "macl", 0x1E: "gbr", 0x3E: "ssr", 0x4E: "spc", 0xFA: "dbr", 0x2E: "vbr"}
            if k & 0x8F == 0x83: r[n] = v - 4 & M; self.store(r[n], 4, self.bank[m & 7]); return
            if k in push: r[n] = v - 4 & M; self.store(r[n], 4, getattr(self, push[k])); return
            if k in pop: setattr(self, pop[k], self.load(v, 4)); r[n] = v + 4 & M; return
            if k == 0x07: x = self.load(v, 4); r[n] = v + 4 & M; self.set_sr(x); return
            if k in put: setattr(self, put[k], v); return
            if k == 0x0E: self.set_sr(v); return
        raise Stop(f"unknown instruction {op:04X} at {pc:08X}")
