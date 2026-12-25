#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-nine-mb-programs-study.md 7.2 (R3): the saved report's four lines
on where the game stood, in a linked TOY_FREEZE_ROWS=1 reader.

toy_freeze_take and the report writer of the build's worker run as linked in
tests/sh4_mini.py (with STC VBR added), on a stack made the way a game makes
it: every push of its interrupt entry, in its order, with values of this
test's. The cases for each program: a main program stopped in a loop, with
the controller's interrupt over it; the same with another interrupt under
that one; an old interrupt's words left in the main program's own frame,
above the real ones; an interrupt on the way back from a disc call, where the
reader has just let interrupts in again (its low part, 8C00, or its worker in
the lease); and a completion that ran from the main program itself. Each must
give the made PC, PR, SR and SP. A masked completion with no interrupt's
words on the stack, and one whose frame lies above VBR, must give the
worker's own frame. A read or a write outside the memory the model has stops
the test.
Then the lines, as the report writes them: the S line lists the return
addresses, the nearest first; with every number eight digits long and six
addresses the four take 293 bytes (281 with the numbers a real call can
have, of the report's 1,012); and a line that no longer fits is left out
whole.

Usage: test_toy_freeze_rows.py BUILD_DIR [1ST_READ.BIN ...]
  An authored program always runs. The owner's programs are read in place:
  Star Gladiator 2 (trial and full game, J) and Plasma Sword (US, E). Their
  own interrupt entry gives the order of its pushes. Addresses are printed,
  never program bytes."""
import hashlib
import re
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
from sh4_mini import Machine  # noqa: E402

LOAD, VBR = 0x8C010000, 0x8C00F400
LEASE = 0x8C923F80
# The first 8 bytes of the SHA-256: name, the SDK's interrupt entry, and a
# place inside the loop of the wait for a free, ready drive.
PROGRAMS = {
    "21d80772199f159d": ("Star Gladiator 2 trial (J)", 0x8C8E4728, 0x8C806AD0),
    "7b33bdd5a66a919d": ("Star Gladiator 2 (J)", 0x8C8E4828, 0x8C806AD0),
    "925624720fa1825f": ("Plasma Sword (US)", 0x8C8E4848, 0x8C806AB0),
    "ece7c3532e3e8bf7": ("Plasma Sword (E)", 0x8C8E5B28, 0x8C807190),
}
FIRST_SEVEN = ["ssr", "spc", "pr", "gbr", "vbr", "mach", "macl"]
SINGLE = {0x4F33: "ssr", 0x4F43: "spc", 0x4F22: "pr", 0x4F13: "gbr", 0x4F23: "vbr", 0x4F02: "mach",
          0x4F12: "macl", 0x4F03: "sr", 0x4F52: "fpul", 0x4F62: "fpscr"}


class Sh4(Machine):
    def _execute(self, op, in_slot):
        if op & 0xF0FF == 0x0022:       # stc vbr,Rn
            self.r[op >> 8 & 15] = VBR
            self.pc += 2
            self._count("stc vbr")
            return
        super()._execute(op, in_slot)


def half(data, address):
    return struct.unpack_from("<H", data, address - LOAD)[0]


def pushes(data, entry):
    """The interrupt entry's pushes up to its first STC SR,R0, in order."""
    names, at = [], entry + 2           # the first instruction takes back the R1 of the short stub before it
    while (op := half(data, at)) != 0x0002:
        if op in SINGLE:
            names.append(SINGLE[op])
        elif op & 0xFF0F == 0x2F06:
            names.append(f"r{op >> 4 & 15}")
        elif op & 0xFF0F == 0xFF0B:
            names.append("fr")
        at += 2
        assert at < entry + 0x100
    return names


def authored():
    """64 KB of NOPs with five calls: JSR @R3, BSR, BSRF R3, JSR @R0, BSR."""
    data = bytearray(struct.pack("<H", 0x0009) * 0x8000)
    sites = []
    for i, op in enumerate((0x430B, 0xB010, 0x0303, 0x400B, 0xBFF0)):
        at = 0x1000 + 0x100 * i
        struct.pack_into("<H", data, at, op)
        sites.append(LOAD + at + 4)
    return bytes(data), sites


def call_sites(data, count, start=0x8C861000):
    """COUNT return addresses in the program: words after a JSR and its delay slot."""
    found, at = [], start
    while len(found) < count:
        if half(data, at) & 0xF0FF == 0x400B:
            found.append(at + 4)
        at += 2
    return found


class Stack:
    def __init__(self, machine, top):
        self.m, self.sp = machine, top

    def push(self, value):
        self.sp -= 4
        self.m.write(self.sp, value & 0xFFFFFFFF, 4)

    def interrupt(self, names, pc, pr, sr):
        """The entry's store; returns the interrupted SP."""
        sp, known = self.sp, dict(ssr=sr, spc=pc, pr=pr, vbr=VBR, gbr=0x8C7A0000)
        for i, name in enumerate(names):
            self.push(known.get(name, 0x3F800000 + i))
        return sp


def literal(machine, function):
    """The value of the first PC-relative longword load of a linked function."""
    for at in range(function, function + 64, 2):
        op = machine.read_code(at)
        if op >> 12 == 0xD:
            return machine.read(((at + 4) & ~3) + 4 * (op & 255), 4)
    raise AssertionError("no literal")


class Reader:
    def __init__(self, build):
        self.elf = build / "native-worker.elf"
        assert "TOY_FREEZE_ROWS=1" in (build / "toy-suite-config").read_text(), "not a TOY_FREEZE_ROWS=1 build"
        out = subprocess.run(["sh-elf-nm", str(self.elf)], check=True, capture_output=True, text=True).stdout
        names = {line.split()[-1]: int(line.split()[0], 16) for line in out.splitlines() if len(line.split()) == 3}
        self.state, self.take = names["_state"], names["_toy_freeze_take"]
        [writer] = [n for n in names if n.startswith("_toy_report_wire")]
        self.writer, self.first, self.region = names[writer], names["_toy_freeze_first"], names["_reader_capture_region"]

    def machine(self, data):
        m = Sh4()
        m.load_elf(self.elf)
        m.map(0x0C000000, bytes(0x10000))
        m.map(LOAD & 0x1FFFFFFF, data)
        m.map(LEASE & 0x1FFFFFFF, bytes(0x60000))
        m.map(0x0CFF0000, bytes(0x4000))
        assert literal(m, self.take) == self.state + 0x40, "the state's place in the routine's literals"
        return m

    def heartbeat(self, m, s, sr, pr=0x8C8B65FA):
        """The controller server's nine pushes, the worker's 80-byte frame
        below them, and the frame's address, PR and SR in the state."""
        for k in range(9):
            s.push(0x8C8B6590 if not k else k)
        s.sp -= 80
        for offset, value in ((24, s.sp), (28, pr), (32, sr)):
            m.write(self.state + 0x40 + offset, value, 4)

    def answer(self, m):
        out = 0x8CFF0000
        m.call(self.take, out, stack=0x8CFF3F00)
        return [m.read(out + 4 * i, 4) for i in range(4)]

    def rows(self, m, room):
        """The report writer's text in ROOM bytes; the byte behind them stays."""
        m.write(literal(m, self.writer) + 32, LEASE, 4)
        at, text = 0x8CFF1000, 0x8CFF1100
        for i in range(0, 0x480, 4):
            m.write(text + i, 0xA5A5A5A5, 4)
        m.write(at, text, 4)
        m.call(self.writer, at, text + room, 0x8CFF2000, stack=0x8CFF3F00)
        used = m.read(at, 4) - text
        assert used <= room and set(m.bytes_at(text + used, 0x480 - used)) == {0xA5}
        out = m.bytes_at(text, used).decode("ascii")
        return re.findall(r"^(A PC .*|B PC .*|S C .*|Q F .*)\n(.*)\n", out, re.M), used


def main_program(m, names, calls, stale=False):
    """Five calls deep, 40 words of locals each; STALE: an old store in one."""
    s = Stack(m, VBR)
    for i, address in enumerate(calls):
        s.push(address)
        if stale and i == 2:
            s.interrupt(names, 0x8C015432, 0x8C015400, 0x40008000)
        for k in range(40):
            s.push(k)
    return s


def check(reader, name, data, names, calls, wait):
    pr, cases = calls[0], 0
    back = {"back from a disc call": 0x8C007018, "the same, in the worker": 0xAC930000}
    kept = None
    for case in ("interrupt", "nested", "old store", *back, "main program", "no store", "above VBR"):
        m = reader.machine(data)
        s = main_program(m, names, calls, case == "old store")
        if case == "main program":
            reader.heartbeat(m, s, 0x40008001)
            want = [0x8C8B65FA, 0, 0x40008001, s.sp + 80]
        elif case == "no store":        # masked, and no interrupt's words: the worker's own frame
            reader.heartbeat(m, s, 0x400080F1)
            want = [0x8C8B65FA, 0, 0x400080F1, s.sp + 80]
        elif case == "above VBR":
            s.sp = VBR + 0x200
            reader.heartbeat(m, s, 0x400080F1)
            want = [0x8C8B65FA, 0, 0x400080F1, s.sp + 80]
        else:
            at = back.get(case, wait)
            sp = s.interrupt(names, at, pr, 0x40008001)
            if case == "nested":
                for k in range(20):
                    s.push(k)
                s.interrupt(names, 0x8C014100, 0x8C0140F0, 0x40008041)
            for k in range(12):
                s.push(k)
            reader.heartbeat(m, s, 0x400080F1)
            want = [at, pr, 0x40008001, sp]
        got = reader.answer(m)
        assert got == want, (name, case, [hex(v) for v in got], [hex(v) for v in want])
        cases += 1
        if case == "interrupt":
            kept = m
    # The lines, the state's first take, and then room for less and less.
    m = kept
    m.call(reader.take, reader.first, stack=0x8CFF3F00)
    m.write(reader.state + 12, 0x1234, 4)
    rows, used = reader.rows(m, 1012)
    assert [r[0][0] for r in rows] == ["A", "B", "S", "Q"] and rows[0][1] == rows[1][1]
    assert [int(v, 16) for v in rows[2][1].split()] == calls[::-1]
    assert rows[3][1].split()[-1] == "1234"
    region = m.call(reader.region, stack=0x8CFF3F00)
    assert LEASE < region < LEASE + 0x40000, hex(region)
    for i in range(0, 0x4000, 4):       # the disc service's words: eight digits each
        m.write(region + i, 0xFEDCBA98, 4)
    m.write(reader.state + 12, 0xFEDCBA98, 4)
    m.call(reader.take, reader.first, stack=0x8CFF3F00)
    rows, full = reader.rows(m, 1012)
    size = sum(len(a) + len(b) + 2 for a, b in rows)
    assert len(rows) == 4 and size + 9 * (6 - len(calls)) == 293, (len(rows), size)
    seen = set()
    for room in range(full, full - size - 40, -37):
        seen.add(len(reader.rows(m, room)[0]))
    assert 4 in seen and min(seen) < 4
    print(f"{name}: {len(names)} pushes, {cases} cases as made, five calls listed, at most {size} bytes for the four lines")


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    reader = Reader(Path(sys.argv[1]))
    data, calls = authored()
    check(reader, "authored program", data, FIRST_SEVEN + ["fr"] * 40 + ["r%d" % i for i in range(10)], calls,
          LOAD + 0x2000)
    for path in sys.argv[2:]:
        data = Path(path).read_bytes()
        name, entry, wait = PROGRAMS[hashlib.sha256(data).hexdigest()[:16]]
        names = pushes(data, entry)
        assert names[:7] == FIRST_SEVEN, (name, names[:7])
        check(reader, name, data, names, call_sites(data, 5), wait)
    print("test_toy_freeze_rows: ok" + ("" if sys.argv[2:] else " (authored program only)"))


if __name__ == "__main__":
    main()
