"""Stops study helper: SH-4 code references in one startup program image (load 8C010000). Reads the program in
place; returns addresses only."""
import struct, array
LOAD = 0x8c010000
def phys(a): return a & 0x1fffffff
class Image:
    def __init__(self, path, n):
        self.b = open(path, 'rb').read()[:n]
        self.n = len(self.b)
        self.base = LOAD
        self._loads = None
        self._bsr = None
        self._words = None
        self.hw = array.array('H', self.b[:self.n & ~1])
    def words(self):
        """physical address -> [literal address] for every aligned word that names a cached, uncached or physical
        alias inside the image."""
        if self._words is None:
            d = {}
            lo, hi = phys(self.base), phys(self.base) + self.n
            wa = array.array('I', self.b[:self.n & ~3])
            for i, v in enumerate(wa):
                if v >> 29 in (0, 4, 5) and lo <= (v & 0x1fffffff) < hi:
                    d.setdefault(v & 0x1fffffff, []).append(self.base + 4 * i)
            self._words = d
        return self._words
    def inside(self, a, w=2):
        o = phys(a) - phys(self.base)
        return 0 <= o and o + w <= self.n
    def h(self, a):
        o = phys(a) - phys(self.base)
        return struct.unpack_from('<H', self.b, o)[0]
    def w(self, a):
        o = phys(a) - phys(self.base)
        return struct.unpack_from('<I', self.b, o)[0]
    def loads(self):
        """literal address -> [(pc, rn)] for every mov.l @(disp,PC),Rn in the image."""
        if self._loads is None:
            d = {}
            for i, op in enumerate(self.hw):
                if op & 0xf000 == 0xd000:
                    pc = self.base + 2 * i
                    lit = ((pc + 4) & ~3) + 4 * (op & 0xff)
                    d.setdefault(lit, []).append((pc, (op >> 8) & 15))
            self._loads = d
        return self._loads
    def branches(self):
        """target -> [(pc, kind)] for every bsr/bra in the image."""
        if self._bsr is None:
            d = {}
            for i, op in enumerate(self.hw):
                k = op >> 12
                if k in (0xa, 0xb):
                    disp = op & 0xfff
                    if disp & 0x800: disp -= 0x1000
                    pc = self.base + 2 * i
                    d.setdefault(pc + 4 + 2 * disp, []).append((pc, 'bsr' if k == 0xb else 'bra'))
            self._bsr = d
        return self._bsr
def writes(op, r):
    """Does this instruction write general register r (as a destination, or a pointer it moves)?"""
    hi, n, m, lo = op >> 12, (op >> 8) & 15, (op >> 4) & 15, op & 15
    low = op & 0xff
    if hi == 0x6: return n == r or (lo in (0x4, 0x5, 0x6) and m == r)
    if hi in (0x5, 0x7, 0x9, 0xd, 0xe): return n == r
    if hi == 0x0:
        if n != r: return lo == 0xf and m == r
        return lo in (0x2, 0xa, 0xc, 0xd, 0xe, 0xf) or low == 0x29
    if hi == 0x2: return (n == r and lo in (0x4, 0x5, 0x6, 0x9, 0xa, 0xb, 0xd))
    if hi == 0x3: return n == r and lo in (0x4, 0x8, 0xa, 0xb, 0xc, 0xe, 0xf)
    if hi == 0x4:
        if lo == 0xf and m == r: return True
        if n != r: return False
        if low in (0x0a, 0x1a, 0x2a, 0x5a, 0x6a, 0xfa, 0x0b, 0x2b, 0x0e, 0x1e, 0x2e, 0x3e, 0x4e, 0x11, 0x15, 0x1b):
            return False
        if (op & 0x8f) == 0x8e: return False
        return True
    if hi == 0x8: return r == 0 and n in (0x4, 0x5)
    if hi == 0xc: return r == 0 and n in (0x4, 0x5, 0x6, 0x7, 0x9, 0xa, 0xb)
    if hi == 0xf: return (lo == 0x9 and m == r) or (lo == 0xb and n == r)
    return False
def control(op):
    hi = op >> 12
    if hi in (0xa, 0xb): return True
    if hi == 0x8 and ((op >> 8) & 15) in (0x9, 0xb, 0xd, 0xf): return True
    if hi == 0x4 and (op & 0xff) in (0x0b, 0x2b): return True
    if hi == 0x0 and (op & 0xff) in (0x0b, 0x03, 0x23, 0x2b): return True
    return False
def refs(img, target, window=24):
    """Every route to target: literal words equal to it (any alias), each PC-relative load of such a word and what
    follows it (jsr/jmp through the same register, or neither within the window), and bsr/bra to it."""
    out = []
    t = phys(target)
    loads = img.loads()
    for lit in img.words().get(t, []):
        users = loads.get(lit, [])
        if not users:
            out.append(dict(kind='word', literal=lit, at=None)); continue
        for pc, rn in users:
            kind, at = 'load', pc
            a = pc + 2
            for _ in range(window):
                if not img.inside(a): break
                op = img.h(a)
                if op == (0x400b | rn << 8): kind, at = 'jsr', a; break
                if op == (0x402b | rn << 8): kind, at = 'jmp', a; break
                if control(op):
                    # the delay slot may still write rn; the transfer ends the window either way
                    break
                if writes(op, rn): break
                a += 2
            out.append(dict(kind=kind, literal=lit, load=pc, at=at))
    for pc, k in img.branches().get(img.base + (t - phys(img.base)), []):
        out.append(dict(kind=k, literal=None, at=pc))
    return out
def entries(img):
    """Function entries: targets of a literal loaded then called (jsr) or of a bsr."""
    loads = img.loads()
    e = set()
    for lit, users in loads.items():
        if not img.inside(lit, 4): continue
        v = img.w(lit)
        if not img.inside(v): continue
        for pc, rn in users:
            a = pc + 2
            for _ in range(24):
                if not img.inside(a): break
                op = img.h(a)
                if op in (0x400b | rn << 8, 0x402b | rn << 8): e.add(img.base + phys(v) - phys(img.base)); break
                if control(op) or writes(op, rn): break
                a += 2
    for t, users in img.branches().items():
        if any(k == 'bsr' for _, k in users) and img.inside(t): e.add(t)
    return sorted(e)
