#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""When a game sets its port split: once, at its start, in its sound
initializer.

usage: python3 -I start_order.py PROGRAM [PROGRAM...]

PROGRAM is a game's boot file (1ST_READ.BIN), the owner's: read, never
copied. Printed: addresses only. No game bytes.

What the chosen design needs of this output: the sound initializer has one
call, and the split call lies in it. So the game sets its split once, at
its start, through the one call site a row edits.

The rest was read for a design the study rejects (docs/cdda-stream-ports-
study.md, the options): edits made by the reader's stage code when the
game first calls the SDK's heap initializer (native_passive_run). That
design needed the heap initializer to be called before the sound
initializer, on every path. The chosen design does not: a catalog's edits
are in the program before its first instruction. The order is kept here
as read.

Per program:
  - the calls of the game's sound initializer: there must be one, the one
    programs.py names, and the split call must lie in the initializer;
  - the routine that holds that call and the routine that calls it
    (paths.py);
  - the SDK's heap initializer, found by its first six instructions
    (2FE6 6E53 741F D2xx D3xx E5E0), the routine that holds its one call
    (the system start), and that routine's calls: they must lie in one of
    the two routines above, before the call that leads to the sound
    initializer;
  - that no backward path from a call of the system start meets the call
    that leads to the sound initializer: the sound initializer cannot run
    first;
  - whether every path to the sound initializer's call passes a call of
    the system start. Printed as found; not required. Where the answer
    is no, the tests before the calls of the system start are printed:
    each must test the answer of the routine that reads the video cable
    type (port A's data register FF800030, bits 8 and 9: 0 VGA, 2 RGB,
    3 composite), found by its instructions. The game calls the system
    start for 3 and for 0, and the walk finds the path where the type is
    neither. On that path the game calls no system start at all, as
    shipped; what it does then was not followed.

Jet Coaster Dream (MANATEE 1, an older SDK) has two calls of the heap
initializer and neither lies in these two routines: its order is not
followed here. It has no split call and no row.
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from paths import Paths  # noqa: E402
from programs import BASE, load  # noqa: E402


def heap_initializers(d):
    out = []
    for at in range(0, len(d) - 12, 2):
        w = struct.unpack_from("<6H", d, at)
        if (w[0] == 0x2FE6 and w[1] == 0x6E53 and w[2] == 0x741F and w[3] & 0xFF00 == 0xD200
                and w[4] & 0xFF00 == 0xD300 and w[5] == 0xE5E0):
            out.append(BASE + at)
    return out


def addresses(items):
    return " ".join("%08x" % a for a in sorted(items)) or "none"


CABLE = (0x4F22, 0xB006, 0x0009, 0x4F26, 0xE403, 0x4019, 0x2409, 0x000B, 0x6043)


def cable_routine(d, at):
    """Whether the routine at `at` answers the cable type: it calls the
    code behind it, which reads the word at FF800030 and keeps 0x300, then
    shifts that right 8 bits and keeps 3."""
    off = at - BASE
    if not 0 <= off <= len(d) - 0x24:
        return False
    if struct.unpack_from("<9H", d, off) != CABLE:
        return False
    w = struct.unpack_from("<6H", d, off + 0x12)
    if w[0] & 0xFF00 != 0xD300 or w[1] & 0xFF00 != 0x9200 or w[2:] != (0x6431, 0x604D, 0x000B, 0x2029):
        return False
    here = at + 0x12
    port = struct.unpack_from("<I", d, ((here + 4) & ~3) + 4 * (w[0] & 255) - BASE)[0]
    mask = struct.unpack_from("<H", d, here + 2 + 4 + 2 * (w[1] & 255) - BASE)[0]
    return port == 0xFF800030 and mask == 0x0300


def cable_test(d, paths, call):
    """The test that guards the system start's call at `call`: within the
    eight instructions before it, a compare of r0 (with 3, or with 0) and a
    branch over the call, after a call of the cable routine with only its
    delay slot between. Returns the value tested and the routine, or None."""
    for back in range(2, 18, 2):
        at = call - back
        word = paths.op(at)
        value = 3 if word == 0x8803 else 0 if word == 0x2008 else None
        if value is None:
            continue
        branch = paths.op(at + 2)
        if branch & 0xFF00 != 0x8B00:       # bf: taken when the answer is another
            return None
        offset = branch & 255
        target = at + 2 + 4 + 2 * (offset - 256 if offset & 128 else offset)
        if not target > call:
            return None
        jsr = paths.op(at - 4)
        load = None
        for k in range(at - 6, at - 14, -2):
            w = paths.op(k)
            if w & 0xF000 == 0xD000 and (w >> 8 & 15) == (jsr >> 8 & 15):
                load = k
                break
        if jsr & 0xF0FF != 0x400B or load is None:
            return None
        routine = struct.unpack_from("<I", d, ((load + 4) & ~3) + 4 * (paths.op(load) & 255) - BASE)[0]
        return (value, routine) if cable_routine(d, routine) else None
    return None


def one(path):
    d, sha, row = load(path)
    if row is None:
        print("%s: not one of the eight programs" % sha)
        return False
    paths = Paths(d)
    print("== %s" % row["name"])
    print("program %s, %d bytes" % (sha, len(d)))
    good = True
    sound = sorted(paths.calls(row["sound_init"]))
    fine = sound == [row["sound_call"]]
    good &= fine
    print("  sound initializer %08x: called at %s; one call, the one programs.py names: %s" % (
        row["sound_init"], addresses(sound), "yes" if fine else "NO"))
    if "site" in row:
        inside = row["sound_init"] < row["site"] < row["sound_init"] + 0x100
        good &= inside
        print("  the split call %08x lies in the sound initializer: %s" % (row["site"], "yes" if inside else "NO"))
    else:
        print("  no split call (MANATEE 1)")
    # the way back to the program's start
    chain = []
    at = row["sound_call"]
    for level in range(2):
        start = paths.routine(at)
        if start is None:
            print("  the call at %08x: no routine start found before it" % at)
            break
        callers = sorted(paths.calls(start))
        chain.append((start, at))
        print("  the call at %08x lies in the routine %08x, called at %s" % (at, start, addresses(callers)))
        if len(callers) != 1:
            break
        at = callers[0]
    found = heap_initializers(d)
    fine = found == [row["heap_init"]]
    good &= fine
    print("  heap initializer by its shape: %s; the one programs.py names: %s" % (addresses(found), "yes" if fine else "NO"))
    heap_calls = sorted(paths.calls(row["heap_init"]))
    print("    called at %s" % addresses(heap_calls))
    for call in heap_calls:
        holder = paths.routine(call)
        if holder is None:
            print("    the call at %08x: no routine start found before it" % call)
            continue
        starts = sorted(paths.calls(holder))
        print("    the call at %08x lies in the routine %08x (the system start), called at %s" % (call, holder, addresses(starts)))
        before = [(c, start, site) for c in starts for start, site in chain if start <= c < site]
        for c, start, site in before:
            print("      %08x lies in the routine %08x before its call at %08x" % (c, start, site))
        if before:
            leads = set(site for start, site in chain)
            first = sorted(set().union(*(paths.passed(c, leads) for c in starts)))
            good &= not first
            print("      a call that leads to the sound initializer can run before one of them: %s" % (
                "no" if not first else "YES, %s" % addresses(first)))
            left = paths.entries(row["sound_call"], set(starts), follow=True)
            print("      every path to the sound initializer's call passes one of them first: %s" % (
                "yes" if not left else "no (%s)" % ", ".join("%s %08x" % item for item in sorted(left))))
            if left:
                tests = [cable_test(d, paths, c) for c in starts]
                fine = None not in tests and sorted(t[0] for t in tests) == [0, 3] and len(set(t[1] for t in tests)) == 1
                good &= fine
                if fine:
                    print("        the calls are made when the routine %08x answers 3 (at %08x) and 0 (at %08x);" % (
                        tests[0][1], starts[[t[0] for t in tests].index(3)], starts[[t[0] for t in tests].index(0)]))
                    print("        that routine reads the cable type (FF800030, bits 8 and 9): 0 VGA, 2 RGB, 3 composite")
                    print("        so the path without the system start is the one where the cable type is neither")
                else:
                    print("        the tests before the calls are not the cable type's: NOT EXPLAINED")
        elif row["engine"] == "bimboosoft-1":
            print("      none of them lies in the two routines above: not followed")
        good &= bool(before) or row["engine"] == "bimboosoft-1"
    return good


def main():
    results = [one(path) for path in sys.argv[1:]]
    print("%d of %d programs as expected" % (sum(results), len(results)))
    return 0 if all(results) else 1


if __name__ == "__main__":
    sys.exit(main())
