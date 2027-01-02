# SPDX-License-Identifier: GPL-3.0-only
"""Runs each game's own read routine before and after the rows of rows.py.

usage: python3 -I read_test.py [ID ...]     (GAMES and KUI_SH as for rows.py)

As read_test.py of ../cdda-sound-memory-games-study, for the five programs of this round. The routine, the game's own
memcpy and the sound library's writer run as the program has them, on tests/sh4_mini.py. Answered here: the disc
library's read (gdFsRead), the divide helpers, the error print, the library's hold on the disc, the two calls that pause
and resume its sound DMA, and the FIFO register, which says "busy" now and then. Checked, for every size and place:
  the same bytes arrive, nothing outside the wanted bytes changes, the same number of sectors is taken, the same answer
  comes back, the caller's registers, stack and interrupt mask come back; the hold is taken once before the first read
  and given back once after the last, also when a read fails; with the rows no disc read is ever asked for a place in
  sound memory, and every read is one sector into the routine's own buffer; a sound file is written in longwords only,
  and by a checked writer with the FIFO found empty before every eighth longword and its DMA paused.
"""
import collections
import json
import os
import random
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path[:0] = [HERE, os.path.join(ROOT, "tests")]
sys.dont_write_bytecode = True
import rows  # noqa: E402
import sh4_mini  # noqa: E402

SOUND, SOUND_BYTES = 0xA0800000, 0x200000
MAIN = 0x8CD00000
STACK_LOW, STACK_TOP = 0x8C00E000, 0x8C00F000
# The routines that the read routine and the writer call and that are answered here.
HELPERS = {
    "030": {0x8C0B6224: "mod", 0x8C0B60B4: "div", 0x8C0BC4B0: "print", 0x8C0B6720: "fill", 0x8C0C1F52: "pause",
            0x8C0C1F86: "resume"},
    "031": {0x8C0B7740: "mod", 0x8C0B75D0: "div", 0x8C0C13C0: "print", 0x8C0B7CFC: "fill"},
    "029": {0x8C0B6260: "mod", 0x8C0B60F0: "div", 0x8C0BC4F4: "print", 0x8C0B675C: "fill", 0x8C0BF7F8: "pause",
            0x8C0BF83A: "resume"},
    "032": {0x8C124B38: "divf", 0x8C11BC28: "print", 0x8C1206A0: "fill", 0x8C1201C0: "pause", 0x8C1201B0: "resume",
            0x8C0FFD60: "hold"},
    "039": {0x8C0B7868: "divf", 0x8C0AF028: "print", 0x8C0B3A00: "fill", 0x8C0B35C0: "pause", 0x8C0B35B0: "resume",
            0x8C0A8060: "hold"},
}
PLAIN = {"031"}  # its library has no checked writer
FIFO = 0xA05F688C


class Machine(sh4_mini.Machine):
    def __init__(self):
        super().__init__()
        self.hooks = {}
        self.fpul = 0
        self.sr = 0x40000000
        self.paused = False
        self.since = self.longest = 0  # longwords into sound memory since the FIFO was last seen empty
        self.checked = 0  # those written with interrupts masked and the DMA paused
        self.polls = 0
        self.sound = collections.Counter()
        self.devices[FIFO] = (self.fifo, None)
        self.low = STACK_TOP

    def fifo(self, width):
        self.polls += 1
        if self.polls % 5 == 0:
            return 0x11
        self.since = 0
        return 0

    def _branch(self, target, delayed):
        super()._branch(target, delayed)
        if self.pc in self.hooks:
            self.hooks[self.pc]()
            self.pc = self.pr

    def _execute(self, op, in_slot):
        if op & 0xF0FF == 0x005A:  # sts fpul,Rn
            self.r[op >> 8 & 15] = self.fpul
        elif op & 0xF0FF == 0x0002:  # stc sr,Rn
            self.r[op >> 8 & 15] = self.sr
        elif op & 0xF0FF == 0x400E:  # ldc Rn,sr
            self.sr = self.r[op >> 8 & 15]
        else:
            super()._execute(op, in_slot)
        self.low = min(self.low, self.r[15])

    def write(self, address, value, width):
        if self.physical(address) >> 21 == 4:
            self.sound[width] += 1
            self.since += 1
            self.longest = max(self.longest, self.since)
            self.checked += self.paused and self.sr & 0xF0 >= 0x40
        super().write(address, value, width)


def run(ident, image, size, dest, fail_at=None):
    p = rows.PROGRAMS[ident]
    m = Machine()
    memory = bytearray(image) + bytes(0x400)  # the writers count their waits just behind some of these programs
    m.map(rows.BASE, memory)
    m.map(STACK_LOW, bytes([0xA5]) * (STACK_TOP + 0x100 - STACK_LOW))
    guard = 64
    area = bytes([0x5A]) * (size + 2 * guard)
    store = m.map(dest - guard, area)
    fd, handle = 3, 0x8C123450
    fixed = "LOCK" in p["marks"]  # the second form of the routine: its buffer lies at a fixed address
    for address, body in ([(p["table"] - 0x820, bytes(0x820 + 64))] if fixed else [(p["table"], bytes(64))]):
        if address + len(body) > rows.BASE + len(memory):
            m.map(address, body)
    m.write(p["table"] + 4 * fd, handle, 4)
    for cell in COUNTERS.get(ident, ()):
        if cell >= rows.BASE + len(memory):
            m.map(cell, bytes(4))
    rnd = random.Random(size)
    data = rnd.randbytes((size + 2047) // 2048 * 2048)
    reads, held = [], []

    def disc():
        r4, count, target = m.r[4], m.r[5], m.r[6]
        assert r4 == handle and target % 32 == 0
        assert not fixed or held == [1]
        if not count:  # the untouched routine asks for no sectors when a file is shorter than one
            reads.append((0, target))
            m.r[0] = 0
            return
        at = sum(r[0] for r in reads)
        reads.append((count, target))
        if fail_at is not None and len(reads) == fail_at:
            m.r[0] = 7
            return
        chunk = data[at * 2048:(at + count) * 2048]
        assert len(chunk) == count * 2048, "read past the wanted sectors"
        s, o = m._find(target, len(chunk))
        s[o:o + len(chunk)] = chunk
        m.r[0] = 0
        for r in range(1, 8):  # nothing the caller may not count on survives
            m.r[r] = 0xBAD00000 | r

    def helper(kind):
        def go():
            if kind == "print":
                m.r[0] = 0
                m.printed += 1
            elif kind in ("pause", "resume"):
                assert m.paused == (kind == "resume")
                m.paused = kind == "pause"
            elif kind == "hold":
                held.append(m.r[4])
                for r in range(8):
                    m.r[r] = 0xBAD10000 | r
            elif kind == "divf":  # leaves every register but r0 and r1 alone: the untouched routine counts on r3
                m.fpul = m.r[4] // m.r[5]
            elif kind == "fill":  # the untouched routine clears its buffer before a file's last sector
                s, o = m._find(m.r[4], m.r[6])
                s[o:o + m.r[6]] = bytes([m.r[5] & 255]) * m.r[6]
            else:
                q, rem = divmod(m.r[1], m.r[0])
                m.r[0] = q if kind == "div" else rem
        return go

    m.printed = 0
    gdfsread = rows.word(image, p["marks"]["READ"])
    m.hooks = {gdfsread: disc, **{a: helper(k) for a, k in HELPERS[ident].items()}}
    answer = m.call(p["entry"], fd, dest, size, stack=STACK_TOP)
    assert m.sr == 0x40000000 and not m.paused
    assert held == ([1, 0] if fixed else [])
    assert bytes(store[:guard]) == area[:guard], "bytes before the buffer changed"
    assert bytes(store[guard + size:]) == area[:guard], "bytes past the end changed"
    low = p["table"] - 0x820 if fixed else STACK_LOW
    high = p["table"] - 2048 if fixed else STACK_TOP - 2048
    return dict(answer=answer, reads=reads, got=bytes(store[guard:guard + size]), data=data[:size], sound=m.sound,
                low=STACK_TOP - m.low, longest=m.longest, checked=m.checked, printed=m.printed,
                own=all(c == 1 and low <= t <= high for c, t in reads))


COUNTERS = {"032": (0x8C1ED2B4,), "039": (0x8C0C8FF4,)}


def alone(ident, data):
    """Nothing else uses the literal that is pointed at the writer, or jumps into the replaced code."""
    p = rows.PROGRAMS[ident]
    half = struct.unpack(f"<{len(data) // 2}H", data[:len(data) // 2 * 2])
    (first, body), writer = rows.assemble(p)[0], p["marks"]["WRITE"]
    after = first + 2 * len(body)
    last = p["fail"]  # everything from the first changed instruction to here is replaced, or reached only from there
    kept = {"032": (0x8C115B54, 0x8C115B5A), "039": (0x8C0A6448, 0x8C0A644C)}.get(ident)  # but for the early way out
    loads, branches = {}, []
    for i, h in enumerate(half):
        pc, low = rows.BASE + 2 * i, h & 255
        if h >> 12 == 0xD:
            loads.setdefault((pc & ~3) + 4 + 4 * low, []).append(pc)
        elif h >> 12 == 0x9:
            loads.setdefault(pc + 4 + 2 * low, []).append(pc)
        elif h >> 12 in (0xA, 0xB):
            branches.append((pc, pc + 4 + 2 * ((h & 0xFFF) - ((h & 0x800) << 1))))
        elif h >> 8 in (0x89, 0x8B, 0x8D, 0x8F):
            branches.append((pc, pc + 4 + 2 * (low - ((low & 0x80) << 1))))
    assert all(first <= pc < last for pc in loads[writer]), "another user of the literal"
    stray = [(pc, to) for pc, to in branches if first < to < last and not first <= pc < last
             and not (kept and kept[0] <= to < kept[1]) and not {pc, pc - 2} & loads.keys()]
    assert not stray, [(hex(a), hex(b)) for a, b in stray]
    assert not kept or after <= kept[0]
    words = struct.unpack(f"<{len(data) // 4}I", data[:len(data) // 4 * 4])
    assert not [w for w in words if first < w < last], "an address in the replaced code"
    return len(loads[writer])


def main():
    for ident in sys.argv[1:] or rows.PROGRAMS:
        p, data = rows.program(ident)
        users = alone(ident, data)
        new = rows.patched(data, rows.rows(p, data))
        with open(os.path.join(os.path.dirname(rows.find(ident)), "startup-info.json")) as f:
            files = json.load(f)["inventory"]
        banks = sorted({e["bytes"] for e in files if (e.get("path") or e.get("name")).upper().endswith((".KAT", ".DRV"))})
        assert all(e % 4 == 0 for e in banks), "a sound file that is not whole longwords"
        sizes = [1, 4, 31, 32, 2044, 2047, 2048, 2049, 2377, 4096, 6144, 65536 + 100] + banks
        cases = widths = 0
        deep, old = [0, 0], set()
        for size in sizes:
            for dest in (SOUND + 0x10000, MAIN):
                if dest == MAIN and size in banks and size != banks[0]:
                    continue
                if dest != MAIN and size % 4:
                    continue
                a, b = run(ident, data, size, dest), run(ident, new, size, dest)
                n = (size + 2047) // 2048
                assert a["answer"] == b["answer"] == 1 and a["got"] == b["got"] == a["data"]
                assert not a["printed"] and not b["printed"]
                assert sum(r[0] for r in a["reads"]) == sum(r[0] for r in b["reads"]) == n
                assert len(b["reads"]) == n and b["own"]
                deep[0], deep[1] = max(deep[0], a["low"]), max(deep[1], b["low"])
                if dest != MAIN:
                    assert set(b["sound"]) == {4} and b["sound"][4] == size // 4
                    if ident not in PLAIN:
                        assert b["checked"] == size // 4 and b["longest"] <= 8
                    old |= set(a["sound"])
                    widths += 1
                cases += 1
        fails = 0
        for size in (2048, 6000, 8192):
            for nth in range(1, (size + 2047) // 2048 + 1):
                assert run(ident, new, size, SOUND + 0x10000, nth)["answer"] == 0
                fails += 1
        assert run(ident, data, 6000, SOUND + 0x10000, 1)["answer"] == 0
        a, b = run(ident, data, banks[-1], SOUND + 0x10000), run(ident, new, banks[-1], SOUND + 0x10000)
        into_sound = sum(c for c, t in a["reads"] if t >> 21 == SOUND >> 21)
        print(f"{p['name']}: ok, {cases} reads alike, {widths} of them into sound memory ({len(banks)} sizes of sound files); "
              f"{fails} failing reads answered 0")
        print(f"  into sound memory: longwords only, by the library's {'plain' if ident in PLAIN else 'checked'} writer; "
              f"the untouched routine's own tail copy wrote {sorted(old)} bytes at a time")
        print(f"  nothing else in the program jumps into the replaced code; the literal that is pointed at the writer was "
              f"loaded {users} time(s), all in the replaced code")
        print(f"  largest sound file: before {len(a['reads'])} disc reads, {into_sound} sectors straight into sound memory; "
              f"after {len(b['reads'])} reads of one sector, none; own stack at most {deep[0]} bytes before, {deep[1]} after")


if __name__ == "__main__":
    main()
