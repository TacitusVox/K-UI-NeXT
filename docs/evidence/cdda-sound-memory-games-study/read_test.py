# SPDX-License-Identifier: GPL-3.0-only
"""Runs each game's own read routine before and after the rows of read_rows.py.

usage: python3 -I read_test.py [ID ...]

The routine, the game's own memcpy and the sound library's acG2Write run as
the program has them, on tests/sh4_mini.py. The disc library's read
(gdFsRead), the divide helpers, the error print and the library's two calls
that pause and resume its sound DMA are answered here, and so is the FIFO
register, which says "busy" now and then. Checked, for every size and place:
  the same bytes arrive, nothing outside the wanted bytes changes, the same
  number of sectors is taken, the same answer comes back, the caller's
  registers, stack and interrupt mask come back; with the rows no disc read
  is ever asked for a place in sound memory and every read is one sector into
  the stack; a sound bank is written in longwords only, by acG2Write with the
  FIFO found empty before every eighth longword and its DMA paused.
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
import read_rows  # noqa: E402
import sh4_mini  # noqa: E402

SOUND, SOUND_BYTES = 0xA0800000, 0x200000
MAIN = 0x8CD00000
STACK_LOW, STACK_TOP = 0x8C00E000, 0x8C00F000
# The helpers the untouched routines call: (kind, address)
HELPERS = {
    "571-T-9702D-50-HYDRO-THUNDER": {0x8C09A664: "mod", 0x8C09A4F4: "div", 0x8C09BF54: "print",
                                     0x8C09EDA4: "pause", 0x8C09EDE6: "resume"},
    "573-T-9702N-HYDRO-THUNDER": {0x8C0AD784: "mod", 0x8C0AD6DC: "div", 0x8C0B1580: "print"},
    "1019-T22901N-ROADSTERS-RC7": {0x8C078528: "mod", 0x8C0783B8: "div", 0x8C078264: "pause", 0x8C0782A6: "resume"},
    "1018-T22901D-50-ROADSTERS": {0x8C07CA68: "mod", 0x8C07C8F8: "div", 0x8C07C7A4: "pause", 0x8C07C7E6: "resume"},
    "131-T40602N-CENTIPEDE": {0x8C168D38: "divf", 0x8C1618E0: "print", 0x8C161840: "pause", 0x8C161882: "resume",
                              0x8C05DDF4: "fill"},
}
FIFO = 0xA05F688C


class Machine(sh4_mini.Machine):
    def __init__(self):
        super().__init__()
        self.hooks = {}
        self.fpul = 0
        self.double, self.pair = False, None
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
        elif op & 0xF0FF == 0x4012:  # sts.l macl,@-Rn
            n = op >> 8 & 15
            self.r[n] -= 4
            self.write(self.r[n], self.macl, 4)
        elif op & 0xF0FF == 0x4016:  # lds.l @Rn+,macl
            n = op >> 8 & 15
            self.macl = self.read(self.r[n], 4)
            self.r[n] += 4
        elif op & 0xF0FF == 0x0002:  # stc sr,Rn
            self.r[op >> 8 & 15] = self.sr
        elif op & 0xF0FF == 0x400E:  # ldc Rn,sr
            self.sr = self.r[op >> 8 & 15]
        elif op == 0xF3FD:  # fschg: Centipede's memcpy moves eight bytes at a time through the FPU
            self.double = not self.double
        elif self.double and op & 0xF00F == 0xF009:  # fmov @Rm+,DRn
            m = op >> 4 & 15
            self.pair = [self.read(self.r[m] + i, 4) for i in (0, 4)]
            self.r[m] += 8
        elif self.double and op & 0xF00F == 0xF00A:  # fmov DRm,@Rn
            n = op >> 8 & 15
            if self.physical(self.r[n]) >> 21 == 4:
                self.sound[8] += 1
            for i in (0, 4):
                super().write(self.r[n] + i, self.pair[i // 4], 4)
        else:
            super()._execute(op, in_slot)
        self.low = min(self.low, self.r[15])

    def write(self, address, value, width):
        if self.physical(address) >> 21 == 4:
            self.sound[width] += 1
            self.since += 1
            self.longest = max(self.longest, self.since)
            self.checked += self.paused and self.sr & 0xF0 == 0xF0
        super().write(address, value, width)


def run(ident, image, size, dest, fail_at=None):
    p = read_rows.PROGRAMS[ident]
    m = Machine()
    m.map(read_rows.BASE, image)
    m.map(STACK_LOW, bytes([0xA5]) * (STACK_TOP + 0x100 - STACK_LOW))
    guard = 64
    area = bytes([0x5A]) * (size + 2 * guard)
    store = m.map(dest - guard, area)
    fd, handle = (3, 0x8C123450) if p["table"] else (0x8C123450, 0x8C123450)
    if p["table"]:
        if p["table"] < read_rows.BASE + len(image):
            m.write(p["table"] + 4 * fd, handle, 4)
        else:
            m.map(p["table"], bytes(4 * fd) + handle.to_bytes(4, "little"))
    rnd = random.Random(size)
    data = rnd.randbytes((size + 2047) // 2048 * 2048)
    reads = []

    def disc():
        r4, count, target = m.r[4], m.r[5], m.r[6]
        assert r4 == handle and target % 32 == 0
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
            elif kind == "divf":
                m.fpul = m.r[4] // m.r[5]
            elif kind == "fill":  # the untouched routine clears its buffer before a file's last sector
                s, o = m._find(m.r[4], m.r[6])
                s[o:o + m.r[6]] = bytes([m.r[5] & 255]) * m.r[6]
            else:
                q, rem = divmod(m.r[1], m.r[0])
                m.r[0] = q if kind == "div" else rem
        return go

    m.printed = 0
    gdfsread = read_rows.word(image, p["read"])
    m.hooks = {gdfsread: disc, **{a: helper(k) for a, k in HELPERS[ident].items()}}
    answer = m.call(p["entry"], fd, dest, size, stack=STACK_TOP)
    assert m.sr == 0x40000000 and not m.paused
    assert bytes(store[:guard]) == area[:guard], "bytes before the buffer changed"
    assert bytes(store[guard + size:]) == area[:guard], "bytes past the end changed"
    return dict(answer=answer, reads=reads, got=bytes(store[guard:guard + size]), data=data[:size], sound=m.sound,
                low=STACK_TOP - m.low, longest=m.longest, checked=m.checked, printed=m.printed)


def alone(ident, data):
    """Nothing else in the program uses the literal that is pointed at the writer, or jumps into the replaced code."""
    p = read_rows.PROGRAMS[ident]
    half = struct.unpack(f"<{len(data) // 2}H", data[:len(data) // 2 * 2])
    first, last = p["pieces"][0][0], p["fail"]  # everything between is replaced or reached only from what is replaced
    loads, branches = {}, []
    for i, h in enumerate(half):
        pc, low = read_rows.BASE + 2 * i, h & 255
        if h >> 12 == 0xD:
            loads.setdefault((pc & ~3) + 4 + 4 * low, []).append(pc)
        elif h >> 12 == 0x9:
            loads.setdefault(pc + 4 + 2 * low, []).append(pc)
        elif h >> 12 in (0xA, 0xB):
            branches.append((pc, pc + 4 + 2 * ((h & 0xFFF) - ((h & 0x800) << 1))))
        elif h >> 8 in (0x89, 0x8B, 0x8D, 0x8F):
            branches.append((pc, pc + 4 + 2 * (low - ((low & 0x80) << 1))))
    if p["write"]:
        assert all(first <= pc < last for pc in loads[p["write"][0]]), "another user of the literal"
    stray = [(pc, to) for pc, to in branches if first < to < last and not first <= pc < last
             and not {pc, pc - 2} & loads.keys()]  # a literal's halfword can look like a branch
    assert not stray, stray
    return len(loads[p["write"][0]]) if p["write"] else 0


def main():
    for ident in sys.argv[1:] or read_rows.PROGRAMS:
        p, data = read_rows.program(ident)
        users = alone(ident, data)
        new = bytes(read_rows.patched(data, read_rows.rows(p, data)))
        with open(os.path.join(read_rows.CORPUS, "games", ident, "startup-info.json")) as f:
            files = json.load(f)["inventory"]
        banks = sorted({e["bytes"] for e in files if (e.get("path") or e.get("name")).upper().endswith(".KAT")})
        sizes = [1, 4, 31, 32, 2044, 2047, 2048, 2049, 2377, 4096, 6144, 65536 + 100] + banks
        cases = widths = 0
        deep, old = [0, 0], set()
        for size in sizes:
            for dest in (SOUND + 0x30040, MAIN):
                if dest != MAIN and 0x30040 + size + 64 > SOUND_BYTES:
                    continue
                if dest == MAIN and size in banks and size != banks[0]:
                    continue
                if dest != MAIN and size % 4:  # no sound bank has such a size, and acG2Write refuses it
                    assert all(e % 4 == 0 for e in banks)
                    continue
                a, b = run(ident, data, size, dest), run(ident, new, size, dest)
                n = (size + 2047) // 2048
                assert a["answer"] == b["answer"] == 1 and a["got"] == b["got"] == a["data"]
                assert not a["printed"] and not b["printed"]
                assert sum(r[0] for r in a["reads"]) == sum(r[0] for r in b["reads"]) == n
                assert len(b["reads"]) == n and all(c == 1 and STACK_LOW <= t < STACK_TOP - 2048 for c, t in b["reads"])
                deep[0], deep[1] = max(deep[0], a["low"]), max(deep[1], b["low"])
                if dest != MAIN:
                    assert set(b["sound"]) == {4} and b["sound"][4] == size // 4
                    if p["write"]:
                        assert b["checked"] == size // 4 and b["longest"] <= 8
                    old |= set(a["sound"])
                    widths += 1
                cases += 1
        # gdFsRead's own frames (60 bytes and the disc driver's) are not counted: the writer's lie beside them.
        assert deep[1] <= deep[0] + 40, "the rows use more stack than the routine did"
        fails = 0
        for size in (2048, 6000, 8192):
            for nth in range(1, (size + 2047) // 2048 + 1):
                assert run(ident, new, size, SOUND + 0x30040, nth)["answer"] == 0
                fails += 1
        assert run(ident, data, 6000, SOUND + 0x30040, 1)["answer"] == 0
        a, b = run(ident, data, banks[-1] if banks[-1] < 0x1C0000 else banks[0], SOUND + 0x30040), run(
            ident, new, banks[-1] if banks[-1] < 0x1C0000 else banks[0], SOUND + 0x30040)
        into_sound = sum(c for c, t in a["reads"] if t >> 21 == SOUND >> 21)
        print(f"{ident}: ok, {cases} reads alike, {widths} of them into sound memory; {fails} failing reads answered 0")
        print(f"  into sound memory: longwords only{', by acG2Write' if p['write'] else ''}; "
              f"the untouched routine's own tail copy wrote {sorted(old)} bytes at a time")
        print("  nothing else in the program jumps into the replaced code"
              + (f"; the literal pointed at acG2Write was loaded {users} time(s), all in the replaced code" if p["write"] else ""))
        print(f"  largest bank: before {len(a['reads'])} disc reads, {into_sound} sectors straight into sound memory; after "
              f"{len(b['reads'])} reads of one sector, none; own stack at most {deep[0]} bytes before, {deep[1]} after")


if __name__ == "__main__":
    main()
