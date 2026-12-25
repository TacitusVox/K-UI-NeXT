#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Count a program's uses of the BIOS vector cells.

Usage: python3 -I bios_vectors.py <1ST_READ.BIN> [...]
For each cell, prints how many literal words hold its address and how many
PC-relative loads read those words. Counts only. The program loads at
8C010000.
"""
import struct
import sys

CELLS = {
    0x8C0000B0: "B0 system info",
    0x8C0000B4: "B4 font",
    0x8C0000B8: "B8 flash",
    0x8C0000BC: "BC GD and setup",
    0x8C0000C0: "C0 GD (ignores r6)",
    0x8C0000E0: "E0 system menu",
}


def main():
    for path in sys.argv[1:]:
        data = open(path, "rb").read()
        print(path.split("/")[-2])
        for cell, name in CELLS.items():
            literals = {i for i in range(0, len(data) - 3, 2)
                        if struct.unpack_from("<I", data, i)[0] == cell}
            loads = 0
            for pc in range(0, len(data) - 1, 2):
                word = struct.unpack_from("<H", data, pc)[0]
                if (word & 0xF000) == 0xD000 and ((pc + 4) & ~3) + (word & 0xFF) * 4 in literals:
                    loads += 1
            print("  cell %s: %d literal words, %d loads" % (name, len(literals), loads))


if __name__ == "__main__":
    main()
