# SPDX-License-Identifier: GPL-3.0-only
"""NBA Showtime's controller library against NFL Blitz 2000's, which plays with the lock pointer as the program has it.

usage: GAMES=DIR[:DIR..] python3 -I library.py     (GAMES as for rows.py)

The two blocks of the library are compared longword by longword: around its initializer and around the routine that
calls it. Longwords that differ must be addresses in both programs, and each distance between them is named once. Then
every place that names the lock's pointer: inside the library the two programs must agree, and outside it only NBA
Showtime's start-up may have one. Prints addresses and counts only."""
import collections
import struct
import sys

sys.path.insert(0, __file__.rsplit("/", 1)[0])
sys.dont_write_bytecode = True
import rows  # noqa: E402

BASE = rows.BASE
NBA = dict(init=0x8C2E8AAC, wrapper=0x8C2D84C8, cell=0x8C2D9768)
BLITZ = {"030": dict(init=0x8C23BCEC, wrapper=0x8C225EE4, cell=0x8C23D930),  # the launch records' values
         "031": dict(init=0x8C2408F4, wrapper=0x8C22A1E4, cell=0x8C242538),
         "029": dict(init=0x8C23E60C, wrapper=0x8C228804, cell=0x8C240250)}
BLOCKS = (("init", -0xB00, 0x1C40), ("wrapper", -0x580, 0x1280))


def words(data, address, count):
    return struct.unpack_from(f"<{count}I", data, address - BASE)


def places(data, cell):
    return [BASE + i for i in range(0, len(data) - 3, 4) if struct.unpack_from("<I", data, i)[0] == cell]


def main():
    _, nba = rows.program("028")
    good = True
    for ident, other in BLITZ.items():
        spec = rows.sm2_programs[ident]
        with open(rows.find(ident), "rb") as f:
            data = f.read()
        assert len(data) == spec["size"] and rows.sm2.zlib.crc32(data) & 0xFFFFFFFF == spec["crc"]
        print(f"{spec['name']}:")
        spans = []
        for name, low, high in BLOCKS:
            a, b = words(nba, NBA[name] + low, (high - low) // 4), words(data, other[name] + low, (high - low) // 4)
            spans.append((NBA[name] + low, NBA[name] + high, other[name] + low - NBA[name] - low))
            moved = [(x, y) for x, y in zip(a, b) if x != y]
            ram = all(z >> 24 in (0x0C, 0x8C, 0xAC) for pair in moved for z in pair)
            far = collections.Counter((y - x) & 0xFFFFFFFF for x, y in moved)
            good &= ram
            print(f"  around the {name} ({NBA[name]:08X} here, {other[name]:08X} there), {high - low} bytes: {len(a) - len(moved)} "
                  f"longwords alike, {len(moved)} addresses moved by {len(far)} distances, "
                  f"{'nothing else differs' if ram else 'AND OTHERS DIFFER'}")
        here, there = places(nba, NBA["cell"]), places(data, other["cell"])
        inside = [(x, x + by) for x in here for low, high, by in spans if low <= x < high]
        outside = sorted(set(here) - {x for x, _ in inside})
        alike = [y for _, y in inside] == there
        good &= alike and len(outside) == 1
        print(f"  the lock's pointer is named {len(there)} times there, {len(here)} times here: "
              f"{'the same places in the library' if alike else 'OTHER PLACES IN THE LIBRARY'}, and here also at "
              f"{', '.join('%08X' % x for x in outside)}, the start-up's")
        here, there = words(nba, NBA["cell"], 1)[0], words(data, other["cell"], 1)[0]
        good &= here == NBA["cell"] + 4 and there == other["cell"] + 4
        print(f"  the pointer in the file: {here:08X} here, {there:08X} there, both right behind it and cached")
    print("PASS" if good else "FAIL")
    return not good


if __name__ == "__main__":
    sys.exit(main())
