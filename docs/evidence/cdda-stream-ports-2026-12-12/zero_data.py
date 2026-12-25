#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Print what a game's runtime start clears before the game's own code runs,
and whether the game's table of sound port handles lies in it.

usage: python3 -I zero_data.py PROGRAM [PROGRAM...]

PROGRAM is a game's boot file (1ST_READ.BIN), the owner's: read, never
copied. Its handle table's address comes from programs.py. Printed:
addresses only.

The runtime start of these programs (Hitachi's compiler) has two clearing
loops, known by their instruction words: one stores zero words from the
address in one cell up to the address in another, one stores zero bytes the
same way. The cells are in the program; their values are printed.
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from programs import BASE, load  # noqa: E402

LOOPS = (("words", (0x2542, 0x7504, 0x6362, 0x3532)), ("bytes", (0x2540, 0x7501, 0x6262, 0x3522)))


def main():
    good = True
    for path in sys.argv[1:]:
        data, sha, row = load(path)
        if row is None:
            print("%s: not one of the eight programs" % sha)
            good = False
            continue
        table = row["table"]
        words = struct.unpack_from("<%dH" % (len(data) // 2), data)

        def long_at(address):
            return struct.unpack_from("<I", data, address - BASE)[0]

        print("%s (%s, %d bytes); handle table %08x..%08x" % (row["name"], sha, len(data), table, table + 0x100))
        inside = False
        for name, shape in LOOPS:
            for i in range(len(words) - 4):
                if words[i:i + 4] != shape:
                    continue
                cells = []
                for k in range(i - 1, i - 8, -1):
                    if words[k] >> 12 == 0xD:
                        pc = BASE + 2 * k
                        cells.append(long_at((pc & ~3) + 4 + (words[k] & 255) * 4))
                    if len(cells) == 2:
                        break
                if len(cells) != 2 or not all(BASE <= c < BASE + len(data) - 3 for c in cells):
                    continue
                first, last = sorted(long_at(c) for c in cells)
                covers = first <= table and table + 0x100 <= last
                inside |= covers
                print("  loop at %08x clears %s from %08x to %08x (cells %s)%s" % (
                    BASE + 2 * i, name, first, last, " ".join("%08x" % c for c in sorted(cells)), ": the table lies in it" if covers else ""))
        print("  the table is cleared at the start: %s" % ("yes" if inside else "NOT SHOWN"))
        good &= inside
    return 0 if good else 1


if __name__ == "__main__":
    sys.exit(main())
