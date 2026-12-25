# SPDX-License-Identifier: GPL-3.0-only
"""The four programs, read in place from B2_CORPUS, and the same function in another of them by its instructions' shape."""
import bisect
import os
import struct
from pathlib import Path

BASE = 0x8C010000
DISCS = {'T': ('1230-6107181-STAR-GLADIATOR-2', 'Star Gladiator 2, trial (Japan)', 0x8C804EA0),
         'J': ('1231-T1204M-STAR-GLADIATOR-2', 'Star Gladiator 2 (Japan)', 0x8C804EA0),
         'U': ('891-T1207N-PLASMA-SWORD', 'Plasma Sword (US)', 0x8C804E80),
         'E': ('890-T7005D-50-PLASMA-SWORD', 'Plasma Sword (Europe)', 0x8C805560)}


class Program:
    def __init__(self, key):
        self.key = key
        folder, self.title, self.code = DISCS[key]
        self.folder = Path(os.environ['B2_CORPUS']) / 'games' / folder
        self.data = (self.folder / '1ST_READ.BIN').read_bytes()
        self.end = BASE + len(self.data)
        self._starts = None

    def inside(self, address, count=1):
        return BASE <= address and address + count <= self.end

    def h16(self, address):
        return struct.unpack_from('<H', self.data, address - BASE)[0]

    def h32(self, address):
        return struct.unpack_from('<I', self.data, address - BASE)[0]

    def starts(self):
        """Addresses that a BSR reaches or that a PC-relative longword load names, in the code, sorted."""
        if self._starts is None:
            words = struct.unpack_from(f'<{(self.end - self.code) // 2}H', self.data, self.code - BASE)
            found = set()
            for i, op in enumerate(words):
                pc = self.code + 2 * i
                if op >> 12 == 0xB:
                    d = op & 0xFFF
                    found.add(pc + 4 + 2 * (d - 0x1000 if d & 0x800 else d))
                elif op >> 12 == 0xD:
                    at = ((pc + 4) & ~3) + 4 * (op & 255)
                    if self.inside(at, 4) and self.code <= (v := self.h32(at)) < self.end and not v & 1:
                        found.add(v)
            self._starts = sorted(a for a in found if self.inside(a, 2))
        return self._starts

    def start_of(self, address):
        s = self.starts()
        i = bisect.bisect_right(s, address)
        return s[i - 1] if i else None


def named(program, address):
    """Whether anything in the program can reach ADDRESS: a BSR or BRA to it, or its value in any aligned word."""
    if address in program.starts() or struct.pack('<I', address) in program.data and any(
            program.h32(at) == address for at in range(BASE, program.end - 3, 4)):
        return True
    for at in range(address - 0x1000, address + 0x1000, 2):
        if program.inside(at, 2) and (op := program.h16(at)) >> 12 == 0xA:
            d = op & 0xFFF
            if at + 4 + 2 * (d - 0x1000 if d & 0x800 else d) == address:
                return True
    return False


def shape(program, address, count):
    """The instructions without what a linker moves: literal and branch distances."""
    out = []
    for i in range(count):
        op = program.h16(address + 2 * i)
        top = op >> 12
        out.append(('L', op & 0xF00) if top == 0xD else ('W', op & 0xF00) if top == 9 or op >> 8 == 0xC7 else
                   ('B', top) if top in (0xA, 0xB) else op)
    return out


def same(a, b, address, span=0x4000):
    """The address in B of the function at ADDRESS in A: the place within SPAN whose first instructions have the same shape
    (24, else 16, else 10 of them). Where several have, the one that goes on the same for longest, if one does."""
    def alike(at):
        n = 0
        for x, y in zip(shape(a, address, 64), shape(b, at, 64)):
            n += x == y
        return n
    for count in (24, 16, 10):
        want = shape(a, address, count)
        found = [at for at in range(address - span, address + span, 2)
                 if b.inside(at, 128) and b.h16(at) & 0xF000 == a.h16(address) & 0xF000 and shape(b, at, count) == want]
        if len(found) == 1:
            return found[0]
        if found:
            best = sorted(((alike(at), at) for at in found), reverse=True)
            return best[0][1] if best[0][0] > best[1][0] else None
    return None
