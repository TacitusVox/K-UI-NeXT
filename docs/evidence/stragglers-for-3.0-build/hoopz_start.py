# SPDX-License-Identifier: GPL-3.0-only
"""NBA Hoopz's search for its music's first sound: the game's own routine (tests/sh4_mini.py) against the reader's real
disc service and run reader (tests/bgrun_music_read.c, on a model of the card). It runs with each of the two earlier
builds' changes and with today's. The game's own call for the kind of sector goes through the drive's vector, as on the
console. Its library's open, read and wait are answered here with the request the console's stop page shows: DMAREAD,
150 sectors, flags 0. The track holds silence up to a chosen sample, then sound.
usage: python3 hoopz_start.py SERVICE 1ST_READ.BIN FAD [1ST_READ.BIN FAD ..]
  SERVICE is test-bgrun-demand-ubsan from tests/run_bgrun_demand.py --music; the programs are the owner's; FAD is track
  4's start + 150."""
import re
import struct
import subprocess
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


class Refused(Exception):
    pass


class Service:
    """The reader's disc service and run reader, in a program of their own."""
    def __init__(self, path, lba, silence):
        self.p = subprocess.Popen([path, "serve"], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        assert self.ask(f"S {lba} {silence}") == [0]

    def ask(self, line):
        self.p.stdin.write(line.encode() + b"\n")
        self.p.stdin.flush()
        return [int(x) for x in self.p.stdout.readline().split()]

    def close(self):
        self.p.stdin.close()
        self.p.wait()


def run(service, program, entry, fad, silence):
    """silence: samples before the track's first sound. Returns the routine's answer, the kinds asked for, and the read."""
    m, kinds, asked = Machine(), [], []
    m.map(LOAD, program)
    m.map(0x8C00E000, bytes(0x2000))
    m.map(0x8C0000BC, struct.pack("<I", VECTOR))
    literal = lambda k: struct.unpack_from("<I", program, entry - LOAD + k)[0]
    toc, opened, read, state, close = (literal(k) for k in (0x12C, 0x138, 0x140, 0x148, 0x14C))
    disc = Service(service, fad - 150, silence)

    def get_toc(area, out, _):
        m.write(out + 4 * 3, 0x01000000 | fad, 4)
        return 0

    def vector(address, *_):
        assert (m.r[6], m.r[7]) == (0, 10)                         # DATATYPE, the only call that reaches the vector here
        words = [m.read(address + 4 * k, 4) for k in range(4)]
        result, *now = disc.ask("M " + " ".join(map(str, words)))
        for k, word in enumerate(now):
            m.write(address + 4 * k, word, 4)
        kinds.append((words, now, result))
        return result

    def request(_handle, _size, buffer):
        start, count = asked[-1]
        size = count * 2352
        assert not buffer & 31
        token, status = disc.ask(f"R {start} {count}")
        if token <= 0:
            raise Refused(f"DMAREAD of {count} sectors at LBA {start - 150:08X} refused")
        assert status == 2
        store, offset = m._find(buffer, size)
        store[offset:offset + size] = disc.p.stdout.read(size)
        return count

    m.stubs = {toc: get_toc, VECTOR: vector, opened: lambda a, n, _: asked.append((a, n)) or 1, read: request,
               state: lambda *a: 1, close: lambda *a: 0}
    try:
        return m.call(entry, 4, stack=0x8C00FF00), kinds, asked
    finally:
        disc.close()


def patched(original, rows):
    program = bytearray(original)
    for offset, old, new in rows:
        assert struct.unpack_from("<H", program, offset)[0] == old
        struct.pack_into("<H", program, offset, new)
    return bytes(program)


VECTOR = 0x8C001000
service = sys.argv[1]
for path, fad in zip(sys.argv[2::2], map(int, sys.argv[3::2])):
    original = Path(path).read_bytes()
    entry, name = PROGRAMS[zlib.crc32(original)]
    rows = [e for e in edits(name) if 0 <= e[0] - (entry - LOAD) < 0x160]
    kind = [e for e in rows if e[1] == 0x0200]
    assert len(rows) == 4 and len(kind) == 1
    print(f"{path.split('/')[-2]}, track 4 at LBA {fad - 150:08X}")
    for label, chosen in (("as the game is (reader 4681e129be1d)", []),
                          ("reading from the track (reader 073694024ec2)", [e for e in rows if e not in kind]),
                          ("the kind of sector alone", kind)):
        try:
            run(service, patched(original, chosen), entry, fad, 0)
        except Refused as stop:
            print(f"  {label}: {stop}")
        else:
            raise SystemExit("not refused: " + label)
    places = [0, 1, 587, 588, 589, 1175, 1176, 5000, 22050, 44098, 44099, 88000]
    for first in places:
        answer, kinds, asked = run(service, patched(original, rows), entry, fad, first)
        assert asked == [(fad, 150)] and [k[2] for k in kinds] == [0, 0, 0], (kinds, asked)
        before, music, after = kinds
        assert music[0] == [0, 0x1000, 0, 2352] and after[0][0] == 0 and after[0][1:] == before[1][1:], kinds
        want = fad + min(first // SAMPLES, 75)
        print(f"  today's changes, first sound at sample {first}: {answer - fad:+d} sectors")
        assert abs(answer - want) <= 1, (first, answer, want)
    print(f"PASS {path.split('/')[-2]}: three ways refused, and {len(places)} searches that end at the right sector")
