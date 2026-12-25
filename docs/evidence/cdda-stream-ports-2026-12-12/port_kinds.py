#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Which kinds of sound port a game opens.

usage: python3 -I port_kinds.py PROGRAM [PROGRAM...]

PROGRAM is a game's boot file (1ST_READ.BIN), the owner's: read, never
copied. Printed: addresses and the kind's word. No game bytes.

The sound library opens a port of any kind through one common routine: an
open routine for a kind checks the handle's cell, puts the kind in r5 and
calls it. The kind is four letters ('SHOT' one-shot, 'PSTM' stream, 'MIDI')
in the sd 2 library and a small number in sd 1.00.24.

  - the one-shot open is the one programs.py names. The common routine is
    the first routine it calls;
  - every load of the common routine's address is taken as a call of it
    from an open routine, but the one load into r4 inside the common
    routine itself (it reports its errors with its own start too). The
    kind is what the two instructions around the call put in r5;
  - an open routine names its own start in its literal pool (it reports
    its errors with it): the start is the pool word that lies at most 0x60
    bytes before the call. Every other reference to that start is a call
    of the open routine by the game.

Expected: one open routine reaches the common routine, the one-shot one,
and the game calls it only in its sound initializer. Then the game opens no
stream port and no MIDI port: it has no handle to play one with.

The letters are also looked for as words anywhere else (the sd 2 library
compares a handle's kind with them); those loads are listed, not counted
as opens.
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from programs import BASE, half, load, word  # noqa: E402
from sweep import refs  # noqa: E402

LETTERS = {struct.unpack("<I", t)[0]: t.decode() for t in (b"SHOT", b"PSTM", b"MIDI")}


def literal(d, at):
    """The word a PC-relative long load at `at` reads."""
    return word(d, ((at + 4) & ~3) + 4 * (half(d, at) & 255))


def first_call(d, start):
    """The first JSR in the routine at `start` and the routine it calls."""
    held = {}
    for at in range(start, start + 0x80, 2):
        op = half(d, at)
        if op & 0xF000 == 0xD000:
            held[op >> 8 & 15] = (at, literal(d, at))
        elif op & 0xF0FF == 0x400B and (op >> 8 & 15) in held:
            # skip the error report: it is called with the routine's own start in r4
            target = held[op >> 8 & 15][1]
            if held.get(4, (0, 0))[1] != start:
                return at, target
    return None, None


def kind_at(d, load_at):
    """What r5 holds at the call that follows a load of the common routine:
    the delay slot's or the two instructions' before."""
    reg = half(d, load_at) >> 8 & 15
    for jsr in range(load_at + 2, load_at + 8, 2):
        if half(d, jsr) == (0x400B | reg << 8):
            for at in (jsr + 2, jsr - 2, jsr - 4, load_at - 2):
                op = half(d, at)
                if op & 0xFF00 == 0xE500:               # mov #k,r5
                    return jsr, "%d" % (op & 255)
                if op & 0xFF00 == 0xD500:               # mov.l literal,r5
                    value = literal(d, at)
                    return jsr, "'%s'" % LETTERS[value] if value in LETTERS else "%08x" % value
            return jsr, "?"
    return None, "?"


def own_start(d, at):
    for lit in range((at + 4) & ~3, at + 0x80, 4):
        if lit - BASE + 4 > len(d):
            break
        value = word(d, lit)
        if at - 0x60 <= value <= at and not value & 1:
            return value
    return None


def one(path):
    d, sha, row = load(path)
    if row is None:
        print("%s: not one of the eight programs" % sha)
        return False
    print("== %s" % row["name"])
    print("program %s, %d bytes" % (sha, len(d)))
    call, common = first_call(d, row["open"])
    if common is None:
        print("  the one-shot open %08x: no call found" % row["open"])
        return False
    print("  the one-shot open %08x calls the common open routine %08x (at %08x)" % (row["open"], common, call))
    loads = [pc for pc, kind in refs(d, common) if kind.startswith("mov.l")]
    opens = []
    for pc in loads:
        if common <= pc < common + 0x180 and half(d, pc) & 0xFF00 == 0xD400:
            print("    loaded into r4 at %08x, inside itself: its own name, for its error report" % pc)
            continue
        jsr, kind = kind_at(d, pc)
        start = own_start(d, pc)
        if jsr is None or start is None:
            print("    its address is loaded at %08x: not a call from an open routine (NOT EXPLAINED)" % pc)
            opens.append((None, kind, []))
            continue
        callers = sorted(a for a, k in refs(d, start) if not start <= a < start + 0x80)
        opens.append((start, kind, callers))
        print("    called at %08x with the kind %s, in the open routine %08x, which the game calls at %s" % (
            jsr, kind, start, " ".join("%08x" % a for a in callers) or "no place"))
    fine = (len(opens) == 1 and opens[0][0] == row["open"]
            and all(row["sound_init"] <= a < row["sound_init"] + 0x100 for a in opens[0][2]) and bool(opens[0][2]))
    print("  one open routine, the one-shot one, called only in the sound initializer %08x: %s" % (
        row["sound_init"], "yes" if fine else "NO"))
    inside = {}
    for value, text in sorted(LETTERS.items(), key=lambda item: item[1]):
        others = [pc for pc, kind in refs(d, value) if kind.startswith("mov.l") and not row["open"] <= pc < row["open"] + 0x80]
        inside[text] = others
    if any(inside.values()):
        print("  the kinds' letters loaded elsewhere (compares inside the library): %s" % "; ".join(
            "'%s' at %s" % (text, " ".join("%08x" % pc for pc in pcs) or "no place") for text, pcs in sorted(inside.items())))
        near = all(any(abs(pc - common) < 0x80 for pc in pcs) for pcs in inside.values() if pcs)
        print("    one set of them lies in the common open routine: %s" % ("yes" if near else "no"))
    else:
        print("  the kinds' letters are loaded nowhere else")
    return fine


def main():
    results = [one(path) for path in sys.argv[1:]]
    print("%d of %d programs as expected" % (sum(results), len(results)))
    return 0 if all(results) else 1


if __name__ == "__main__":
    sys.exit(main())
