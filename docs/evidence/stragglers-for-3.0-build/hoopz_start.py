# SPDX-License-Identifier: GPL-3.0-only
"""NBA Hoopz's search for its music's first sound, the game's own routine run on the PC (tests/sh4_mini.py), as it is and
with reader hs's changed numbers. The disc calls are answered here: the gap before track 4 is silent, and the track holds
one sound at a chosen sample. Both must give the same sector, and the changed one must ask for no sector before the track.
usage: python3 hoopz_start.py 1ST_READ.BIN FAD [1ST_READ.BIN FAD ..]   (the owner's programs; FAD is track 4's start + 150)"""
import re
import struct
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "tests"))
import sh4_mini

LOAD, M32, SAMPLES = 0x8C010000, 0xFFFFFFFF, 588
PROGRAMS = {0xD2146285: (0x8C05FCC0, "kui_memory_fit_nba_hoopz"), 0xCC072DDF: (0x8C05FD80, "kui_memory_fit_nba_hoopz_eu")}


class Machine(sh4_mini.Machine):
    """The interpreter with the multiply registers on the stack, the 64-bit multiply, and answers for the disc calls."""
    stubs = {}

    def _execute(self, op, in_slot):
        n, m, low = op >> 8 & 15, op >> 4 & 15, op & 0xFF
        if op >> 12 == 4 and low in (0x02, 0x12):
            self.r[n] = (self.r[n] - 4) & M32
            self.write(self.r[n], self.mach if low == 2 else self.macl, 4)
        elif op >> 12 == 4 and low in (0x06, 0x16):
            value = self.read(self.r[n], 4)
            self.r[n] = (self.r[n] + 4) & M32
            self.mach, self.macl = (value, self.macl) if low == 6 else (self.mach, value)
        elif op >> 12 == 3 and op & 15 == 5:
            product = self.r[n] * self.r[m]
            self.mach, self.macl = product >> 32, product & M32
        else:
            super()._execute(op, in_slot)

    def step(self):
        if self.pc in self.stubs:
            self.r[0] = self.stubs[self.pc](*self.r[4:7]) & M32
            self.pc = self.pr
        else:
            super().step()


def edits(name):
    text = (ROOT / "include/kui/game_memory_fit_catalog.inc").read_text()
    body = re.search(r"\b%s\[\] = \{(.*?)\};" % name, text, re.S)[1]
    return [tuple(int(v, 16) for v in e) for e in re.findall(r"\{(0x\w+), (0x\w+), (0x\w+)\}", body)]


def run(program, entry, fad, first):
    """first: the sample of the track that holds its first sound, or None. Returns the routine's answer and its one read."""
    m, asked = Machine(), []
    m.map(LOAD, program)
    m.map(0x8C00E000, bytes(0x2000))
    literal = lambda k: struct.unpack_from("<I", program, entry - LOAD + k)[0]
    toc, mode, opened, read, state, close = (literal(k) for k in (0x12C, 0x134, 0x138, 0x140, 0x148, 0x14C))

    def get_toc(area, out, _):
        m.write(out + 4 * 3, 0x01000000 | fad, 4)
        return 0

    def request(_handle, _count, buffer):
        start, count = asked[-1]
        data = bytearray(count * 2352)
        if first is not None:
            word = (fad - start) * SAMPLES + first
            if 0 <= word < len(data) // 4:
                struct.pack_into("<I", data, 4 * word, 0x00010001)
        store, offset = m._find(buffer, len(data))
        store[offset:offset + len(data)] = data
        return count

    m.stubs = {toc: get_toc, mode: lambda *a: 0, opened: lambda a, n, _: asked.append((a, n)) or 1, read: request,
               state: lambda *a: 1, close: lambda *a: 0}
    return m.call(entry, 4, stack=0x8C00FF00), asked


for path, fad in zip(sys.argv[1::2], map(int, sys.argv[2::2])):
    original = Path(path).read_bytes()
    entry, name = PROGRAMS[zlib.crc32(original)]
    changed = bytearray(original)
    for offset, old, new in edits(name):
        assert struct.unpack_from("<H", changed, offset)[0] == old
        struct.pack_into("<H", changed, offset, new)
    places = [0, 1, 587, 588, 589, 1175, 1176, 5000, 22050, 44098, 44099, None]
    for first in places:
        (a, was), (b, now) = run(original, entry, fad, first), run(bytes(changed), entry, fad, first)
        assert was == [(fad - 75, 150)] and now == [(fad, 150)], (was, now)
        want = fad + (75 if first is None else first // SAMPLES)
        print(f"{'no sound' if first is None else 'first sound at sample ' + str(first)}: {a - fad:+d} and {b - fad:+d} sectors")
        assert abs(a - want) <= 1 and a == b, (first, a, b, want)
    print(f"PASS {path.split('/')[-2]}: the same answer in {len(places)} cases; the read begins at the track, not 75 before it")
