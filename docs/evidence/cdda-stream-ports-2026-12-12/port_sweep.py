#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Which sound ports a game's own code asks for.

usage: python3 -I port_sweep.py PROGRAM [PROGRAM...]

PROGRAM is a game's boot file (1ST_READ.BIN), the owner's: read, never
copied. Printed: addresses and the constants passed. No game bytes.

The game's sound routines are the routines that load the address of its
table of port handles. programs.py names them; every load of the table in
the program must lie in one of them. Each takes a port number in r4,
except the one that stops every port.

For each routine, every call in the program is found and the port is
followed backward over every path that reaches the call (paths.py). A
call is listed under the set of values the port can have there. The
one-pass sweep (sweep.py) is run beside it as a second count: every call
it sees must be among those found.

For Bangai-O the routines take a sound number, not a port: the engine
keeps its own map of ports. Its direct routine takes a channel in r5,
which is followed instead.

Where the port is not a constant on every path, port_bounds.py holds the
instruction words that bound it.
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from paths import Paths  # noqa: E402
from programs import BASE, TREASURE, load  # noqa: E402
from sweep import refs, sweep  # noqa: E402

HEX = set("0123456789abcdef")


def constant(value):
    return set(value) <= HEX


def owners(d, table, named):
    """The named routine each load of the table lies in: the last one that
    starts at or before it. None when a load lies outside the block."""
    first, last = min(named), max(named)
    out = []
    for pc, how in refs(d, table):
        if not first <= pc < last + 0x100:
            return None
        start = max(a for a in named if a <= pc)
        if start not in out:
            out.append(start)
    return sorted(out)


def appears(d, paths, target):
    """How often the address is in the program as four bytes, and whether
    each of those is the literal of a load."""
    read = set()
    for at in paths.loads.get(target, ()):
        read.add((at & ~3) + 4 + (paths.op(at) & 255) * 4)
    needle = struct.pack("<I", target)
    seen = []
    at = d.find(needle)
    while at >= 0:
        seen.append(BASE + at)
        at = d.find(needle, at + 1)
    return len(seen), sorted(seen) == sorted(read)


def survey(d, paths, target, register):
    """(calls by kind, {value set: [sites]}, sites the one-pass sweep sees
    and this does not)."""
    calls = paths.calls(target)
    kinds = {}
    for kind in calls.values():
        kinds[kind] = kinds.get(kind, 0) + 1
    sets = {}
    for at in sorted(calls):
        values = paths.values(at, register)
        sets.setdefault(" | ".join(sorted(values, key=lambda v: (not constant(v), len(v), v))), []).append(at)
    linear = set(at for at, call, row in sweep(d, target, BASE, BASE + (len(d) & ~1) - 2))
    return calls, kinds, sets, sorted(linear - set(calls)), len(linear & set(calls))


def show(sets, register):
    def order(key):
        return (not constant(key), int(key, 16) if constant(key) else 0, key)
    for key in sorted(sets, key=order):
        sites = sets[key]
        print("      r%d = %s: %d" % (register, key, len(sites)))
        for i in range(0, len(sites), 10):
            print("          " + " ".join("%08x" % a for a in sites[i:i + 10]))


def head(name, target, calls, kinds, missed, both, count, literal):
    print("    %s %08x: %d calls (%s); the one-pass sweep sees %d of them%s" % (
        name, target, len(calls), ", ".join("%s %d" % item for item in sorted(kinds.items())) or "none", both,
        " and %d more: %s" % (len(missed), " ".join("%08x" % a for a in missed)) if missed else ""))
    print("      its address is in the program %d times, each the literal of a load: %s" % (count, "yes" if literal else "NO"))


def one(path):
    d, sha, row = load(path)
    if row is None:
        print("%s: not one of the eight programs" % sha)
        return False
    paths = Paths(d)
    print("== %s" % row["name"])
    print("program %s, %d bytes" % (sha, len(d)))
    good = True
    if row["engine"] == "treasure":
        init = row["sound_init"]
        named = {init: "sound initializer"}
        named.update({init + offset: name for name, offset in TREASURE.items()})
        users = owners(d, row["table"], named)
        fine = users == sorted(a for a in named if named[a] != "queue")
        good &= fine
        print("  routines that load the handle table %08x: %s" % (
            row["table"], ", ".join("%s %08x" % (named[a], a) for a in users) if users else "a load outside the sound routines"))
        print("    they are the initializer, direct, flush and fade: %s" % ("yes" if fine else "NO"))
        for name in ("queue", "direct", "flush", "fade"):
            target = init + TREASURE[name]
            calls, kinds, sets, missed, both = survey(d, paths, target, 5)
            count, literal = appears(d, paths, target)
            head(name, target, calls, kinds, missed, both, count, literal)
            good &= not missed and (literal or name == "flush")
            if name != "direct":
                continue
            show(sets, 5)
            # the channel: 0, 1 or 2 as a constant, or an unsigned byte
            fine = all(all(v in ("0", "1", "2") or v.startswith("byte(") for v in key.split(" | ")) for key in sets)
            good &= fine
            print("      every channel is the constant 0, 1 or 2, or an unsigned byte: %s" % ("yes" if fine else "NO"))
        return good
    names = ("sound_init", "play", "status", "stop", "stop_all", "volume", "pitch")
    named = {row[name]: name for name in names}
    users = owners(d, row["table"], named)
    print("  routines that load the handle table %08x: %s" % (
        row["table"], " ".join("%08x" % a for a in users) if users else "a load outside the sound routines"))
    fine = users == sorted(named)
    good &= fine
    print("    they are the seven programs.py names: %s" % ("yes" if fine else "NO"))
    highest = -1
    other = []
    for name in names:
        target = row[name]
        calls, kinds, sets, missed, both = survey(d, paths, target, 4)
        count, literal = appears(d, paths, target)
        head(name.replace("_", "-"), target, calls, kinds, missed, both, count, literal)
        good &= not missed and literal
        if name in ("sound_init", "stop_all"):
            continue      # no port argument
        show(sets, 4)
        for key, sites in sets.items():
            values = key.split(" | ")
            if all(constant(value) for value in values):
                highest = max([highest] + [int(value, 16) for value in values])
            else:
                other += sites
    print("  highest port where it is a constant on every path: %d" % highest)
    print("  calls where it is not: %s" % (" ".join("%08x" % a for a in sorted(other)) or "none"))
    return good


def main():
    results = [one(path) for path in sys.argv[1:]]
    print("%d of %d scanned as expected" % (sum(results), len(results)))
    return 0 if all(results) else 1


if __name__ == "__main__":
    sys.exit(main())
