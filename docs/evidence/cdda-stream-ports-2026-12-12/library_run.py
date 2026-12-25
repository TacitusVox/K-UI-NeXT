#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Run each game's own sound library and sound routines on a host model of
the SH-4, as shipped and with the row's edits made, and print what the
library is asked and what it answers.

usage: python3 -I library_run.py REPO_ROOT PROGRAM [PROGRAM...]

PROGRAM is a game's boot file (1ST_READ.BIN), the owner's. It is read and
never copied; a program is known by its SHA-256. What is printed is
addresses, counts and return values, no game bytes.

The model is tests/sh4_mini.py with the status register added (model.py
beside this file). The program lies at 0x8C010000 in 16 MiB of zeroed RAM,
the stack where the game has it, and plain zeroed memory stands where the
console has the sound chip, sound memory and the system registers. The
library's own initializer runs first, with a zeroed table supplied for each
kernel table it finds missing (the game's system start, which makes them,
is not run); those cells are printed. No sound driver and no sound data are
loaded: a play of a real port is asked of the library and its answer is not
judged. What is judged: the split the game's call site asks for, how many
ports the library then opens, which port handles the game's own routines
pass, and what the library answers for a handle that is NULL. Each library
routine the game called with a NULL handle is then called once more with
one, and every store it makes outside the stack is listed: expected, two
cells, its error report's (error_report.py), so no command leaves for the
driver.

For the three Bangai-O programs a third run makes the call site's three
edits only, without the engine's three: it shows what they are for.

What this is not: the Dreamcast, the sound driver (driver_split.py), or a
console result.
"""
import hashlib
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from model import machine  # noqa: E402
from programs import BASE, PROGRAMS, TREASURE, half, edits  # noqa: E402

STACK = 0x8C00F300
NULL_HANDLE = 0x07000103
NO_PORT_LEFT = 0x05000001


class Session:
    def __init__(self, root, image, row):
        self.Model, self.Fault = machine(root)
        self.image, self.row = image, row
        self.cells = []   # cells of the program that get a zeroed kernel table
        self.chained = []  # those whose table's first word names a second zeroed block

    def fresh(self, patched):
        """patched: how many of the row's edits are made (0, 3 or all)."""
        m = self.Model()
        ram = m.map(0x8C000000, bytes(0x1000000))
        ram[0x10000:0x10000 + len(self.image)] = self.image
        for base, size in ((0xA0700000, 0x10000), (0xA0800000, 0x200000), (0xA05F6000, 0x2000), (0xA0600000, 0x1000)):
            m.map(base, bytes(size))
        for index, cell in enumerate(self.cells):
            m.write(cell, 0x8CE00000 + 0x10000 * index, 4)
            if cell in self.chained:
                m.write(0x8CE00000 + 0x10000 * index, 0x8CE08000 + 0x10000 * index, 4)
        for address, old, new, text in edits(self.row)[:patched]:
            assert m.read(address, 2) == old
            m.write(address, new, 2)
        self.last = m
        return m

    def boot(self, patched):
        """A model with the library initialized: its own initializer, run."""
        m = self.fresh(patched)
        answer = m.call(self.row["lib_init"], 0, 0, 0, stack=STACK, limit=5_000_000)
        if answer:
            raise self.Fault("the library's initializer answered %08x" % answer)
        return m

    def missing(self):
        """After a fault: the kernel table the code wanted, by the last cell
        of the program it named that holds 0. None: the fault is another."""
        m = self.last
        for pc, where, value in reversed(m.literals):
            if BASE <= value < BASE + len(self.image) - 3 and value not in self.cells and \
                    struct.unpack_from("<I", self.image, value - BASE)[0] == 0 and m.read(value, 4) == 0:
                self.cells.append(value)
                return True
        # No new cell: a table already supplied whose own first word is a
        # pointer the code follows.
        for pc, where, value in reversed(m.literals):
            if value in self.cells and value not in self.chained:
                self.chained.append(value)
                return True
        return False

    def run(self, m, entry, args=(), until=()):
        """Run from entry until it returns or the PC comes to one of `until`.
        Returns the calls it made itself (not its callees'), as
        (target, r4, r5, r6, r7, answer)."""
        for index, value in enumerate(args):
            m.r[4 + index] = value & 0xFFFFFFFF
        m.r[15] = STACK
        m.pr = m.RETURN
        m.pc = entry
        m.calls, m.frames = [], []
        steps = 0
        while m.pc != m.RETURN and m.pc not in until:
            m.step()
            steps += 1
            if steps > 20_000_000:
                raise self.Fault("step limit")
        calls = [tuple(c[2:]) for c in m.calls if c[0] == 0]
        m.calls = None
        return calls


def null_again(m, nulls, out):
    """nulls: the calls made with a NULL handle, as run() gives them. Each
    library routine among them is called once more with a NULL handle and
    the same other arguments, its stores logged."""
    first = {}
    for c in nulls:
        first.setdefault(c[0], c)
    cells, answers, stores = set(), set(), 0
    for target in sorted(first):
        c = first[target]
        m.logging, m.log = True, []
        answers.add(m.call(target, 0, c[2], c[3], c[4], stack=STACK))
        m.logging = False
        outside = [address for pc, address, value, width in m.log if not STACK - 0x1000 <= address < STACK]
        stores += len(outside)
        cells.update(outside)
    cells = sorted(cells)
    fine = bool(first) and answers == {NULL_HANDLE} and len(cells) == 2 and cells[1] - cells[0] == 4
    out.append("    the library's routines called with a NULL handle (%s), each called once more with one: answers %s;"
               " stores outside the stack: %d, to the cells %s: %s" % (
                   " ".join("%08x" % t for t in sorted(first)), " ".join("%08x" % a for a in sorted(answers)), stores,
                   " ".join("%08x" % a for a in cells) or "none",
                   "its error report's two, and no command" if fine else "NOT AS EXPECTED"))
    return fine


def spans(values):
    values = sorted(values)
    out, i = [], 0
    while i < len(values):
        j = i
        while j + 1 < len(values) and values[j + 1] == values[j] + 1:
            j += 1
        out.append("%d" % values[i] if i == j else "%d..%d" % (values[i], values[j]))
        i = j + 1
    return ", ".join(out) if out else "none"


def one(root, path):
    image = open(path, "rb").read()
    sha = hashlib.sha256(image).hexdigest()
    row = PROGRAMS.get(sha)
    if row is None or "site" not in row:
        print("%s: not one of the seven programs (SHA-256 %s)" % (os.path.basename(os.path.dirname(path)), sha))
        return False
    print("== %s" % row["name"])
    print("program %s, %d bytes" % (sha, len(image)))
    good = True
    for address, old, new, text in edits(row):
        there = half(image, address)
        print("  %08x holds %04x, the row expects %04x and writes %04x: %s" % (address, there, old, new, "ok" if there == old else "NOT AS EXPECTED"))
        good &= there == old
    if not good:
        return False
    session = Session(root, image, row)
    for _ in range(12):
        out = []
        try:
            good = procedure(session, image, row, out)
        except session.Fault as fault:
            if not session.missing():
                print("\n".join(out))
                print("  FAULT: %s" % fault)
                return False
            continue
        print("\n".join(out))
        print("  %s" % ("as expected" if good else "NOT AS EXPECTED"))
        return good
    print("  no run without a fault")
    return False


def procedure(session, image, row, out):
    good = True
    site, table = row["site"], row["table"]
    every = len(edits(row))
    variants = [("as shipped", 0), ("with the row's edits", every)]
    if row["engine"] == "treasure":
        variants.append(("with the call site's three edits only (not the row: what the engine's three are for)", 3))
    for title, made in variants:
        patched = made > 0
        whole = made == every
        m = session.boot(made)
        if not patched:
            out.append("  library initializer %08x ran; kernel tables supplied at cells %s; stores to where the console has no memory: %d%s" % (
                row["lib_init"], " ".join("%08x%s" % (c, "*" if c in session.chained else "") for c in session.cells) or "none", len(m.stray),
                " (all from %s)" % " ".join(sorted(set("%08x" % pc for pc, a in m.stray))) if m.stray else ""))
        # The game's own five instructions at the call site.
        m.logging, m.log = True, []
        calls = session.run(m, site, until=(site + 10,))
        m.logging = False
        target, r4, r5, r6, r7, answer = calls[0]
        split_bytes = [value for pc, address, value, width in m.log if width == 1 and target <= pc < target + 0x100]
        out.append("  %s: the call site calls %08x with (%d, %d, %d); it answers %08x; bytes the routine stores: %s" % (
            title, target, r4, r5, r6, answer, " ".join("%d" % b for b in split_bytes)))
        good &= len(calls) == 1 and target == row["split"] and answer == 0 and \
            (r4, r5, r6) == ((0, 62, 2) if patched else (0, 64, 0))
        # The 64 opens of the game's loop.
        answers = [m.call(row["open"], table + 4 * port, stack=STACK) for port in range(64)]
        handles = [m.read(table + 4 * port, 4) for port in range(64)]
        opened = [port for port in range(64) if answers[port] == 0 and handles[port]]
        refused = sorted(set(answers[port] for port in range(64) if answers[port]))
        step = sorted(set(handles[i + 1] - handles[i] for i in range(len(opened) - 1)))
        out.append("    64 opens: ports %s opened (handles %d bytes apart), %d refused%s; handles of ports 62 and 63: %08x %08x" % (
            spans(opened), step[0] if len(step) == 1 else -1, 64 - len(opened),
            " with %s" % " ".join("%08x" % a for a in refused) if refused else "", handles[62], handles[63]))
        want = list(range(62)) if patched else list(range(64))
        good &= opened == want and len(step) == 1 and (refused == [NO_PORT_LEFT] if patched else not refused)
        good &= not patched or (handles[62] == 0 and handles[63] == 0)
        port_of = {handle: port for port, handle in enumerate(handles) if handle}

        def ports(calls):
            real = sorted(set(port_of[c[1]] for c in calls if c[1] in port_of))
            null = [c for c in calls if c[1] == 0]
            other = [c for c in calls if c[1] and c[1] not in port_of]
            return real, null, other

        if row["engine"] == "bimboosoft":
            calls = session.run(m, row["stop_all"])
            real, null, other = ports(calls)
            out.append("    the game's stop-all: %d calls of %s; real ports %s; NULL handles %d, answered %s" % (
                len(calls), " ".join(sorted(set("%08x" % c[0] for c in calls))), spans(real), len(null),
                " ".join(sorted(set("%08x" % c[5] for c in null))) or "-"))
            good &= len(calls) == 64 and not other and len(null) == (2 if patched else 0) and all(c[5] == NULL_HANDLE for c in null)
            nulls = list(null)
            for name in ("play", "status", "stop", "volume", "pitch"):
                line, library = [], []
                for port in (0, 61, 62, 63):
                    calls = session.run(m, row[name], (port, 0, 0, 0))
                    library = library or ["%08x" % c[0] for c in calls]
                    if patched and port >= 62:
                        fine = bool(calls) and all(c[1] == 0 and c[5] == NULL_HANDLE for c in calls)
                        line.append("port %d %s" % (port, "NULL, every answer %08x" % NULL_HANDLE if fine else "NOT AS EXPECTED: %s" % calls))
                        nulls += [c for c in calls if c[1] == 0]
                    else:
                        fine = bool(calls) and all(c[1] == handles[port] for c in calls)
                        line.append("port %d %s" % (port, "its handle" if fine else "NOT AS EXPECTED: %s" % calls))
                    good &= fine and ["%08x" % c[0] for c in calls] == library
                out.append("    the game's %s routine %08x calls the library's %s: %s" % (name, row[name], " ".join(library), "; ".join(line)))
            if patched:
                good &= null_again(m, nulls, out)
            continue
        init = row["sound_init"]
        queue, direct, flush, fade = (init + TREASURE[k] for k in ("queue", "direct", "flush", "fade"))
        # The flush ends in a jump to the CD music routine: stop there.
        tail = None
        for at in range(flush, flush + 0x140, 2):
            op = half(image, at)
            if op >> 12 == 0xA and half(image, at - 2) & 0xF0FF == 0x60F6:
                disp = op & 0xFFF
                tail = at + 4 + 2 * (disp - 0x1000 if disp & 0x800 else disp)
                break
        used, taken, said = set(), [], []
        sound = 1
        for frame in range(4):
            # 31 new sounds asked for in one frame; the routine answers 1 for each it queues.
            said.append(sum(m.call(queue, sound + n, stack=STACK) for n in range(31)))
            sound += 31
            calls = session.run(m, flush, until=(tail,))
            # Per sound the flush calls the library's stop for the pair's
            # port that played last, then play, volume and one more for
            # the other port (and the remainder helper, which takes no handle).
            real, null, other = ports([c for c in calls if c[1] == 0 or c[1] in port_of])
            tally = {}
            for c in calls:
                if c[1] in port_of:
                    tally[c[0]] = tally.get(c[0], 0) + 1
            counts = sorted(set(tally.values()))
            taken.append(counts[0] if len(counts) == 1 and len(tally) == 4 else -1)
            used.update(real)
            good &= not null
        out.append("    31 new sounds asked for a frame, 4 frames: queued %s, played %s; ports the rotation passes to the library: %s" % (
            " ".join("%d" % t for t in said), " ".join("%d" % t for t in taken), spans(used)))
        good &= said == taken == [28 if whole else 29] * 4 and sorted(used) == list(range(56 if whole else 58))
        line = []
        direct_ports, lost, nulls = set(), {}, []
        for channel in range(4):
            both = set()
            for _ in range(2):
                calls = session.run(m, direct, (1, channel, 0))
                real, null, other = ports(calls)
                both.update(real)
                nulls += null
                good &= not other and all(c[5] == NULL_HANDLE for c in null)
                if null:
                    lost[channel] = lost.get(channel, 0) + len(null)
            line.append("channel %d: %s%s" % (channel, spans(both),
                        " and %d calls with a NULL handle, each answered %08x" % (lost[channel], NULL_HANDLE) if channel in lost else ""))
            direct_ports.update(both)
        out.append("    the direct routine %08x, two plays a channel: %s" % (direct, " | ".join(line)))
        if whole or not patched:
            good &= not lost and sorted(direct_ports) == (list(range(56, 62)) if whole else list(range(58, 64)))
        else:
            # The call site's edits alone: channel 2's pair is 62 and 63,
            # which no longer exist. Its sounds are refused.
            good &= sorted(lost) == [2] and sorted(direct_ports) == list(range(58, 62))
            out.append("      so channel 2 would lose every sound: the row moves the three channels down one pair")
        calls = session.run(m, fade, (1,))
        calls = [c for c in calls if c[1] == 0 or c[1] in port_of]
        real, null, other = ports(calls)
        out.append("    the fade of every port %08x: real ports %s; NULL handles %d, answered %s" % (
            fade, spans(real), len(null), " ".join(sorted(set("%08x" % c[5] for c in null))) or "-"))
        good &= len(null) == (2 if patched else 0) and all(c[5] == NULL_HANDLE for c in null) and real == want
        if patched:
            good &= null_again(m, nulls + null, out)
    return good


def main():
    root = sys.argv[1]
    results = [one(root, path) for path in sys.argv[2:]]
    print("%d of %d programs as expected" % (sum(results), len(results)))
    return 0 if all(results) else 1


if __name__ == "__main__":
    sys.exit(main())
