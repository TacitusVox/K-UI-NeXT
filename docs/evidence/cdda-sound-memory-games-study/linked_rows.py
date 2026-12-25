# SPDX-License-Identifier: GPL-3.0-only
"""The rows through a built reader's own start-up stage.

usage: python3 -I linked_rows.py BUILD

BUILD is a reader's build folder (stage.elf). For each program the stage's
own table row is found by product and version, and the linked hand-over
routine (kui_native_vga_handoff) runs on tests/sh4_mini.py with the owner's
program in memory and with the sizes the stage has there: exec_bytes is what
K-UI's record names, which for Centipede is less than the file. The memory
afterwards must be the program with the rows of read_rows.py and nothing else.
Prints one line for each program.
"""
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path[:0] = [HERE, os.path.join(ROOT, "tests")]
sys.dont_write_bytecode = True
import read_rows  # noqa: E402
import sh4_mini  # noqa: E402

NAMED = {"131-T40602N-CENTIPEDE": 3201376}  # results/launch-answers.txt; every other program is named whole


def text(m, address):
    out = b""
    while (c := m.bytes_at(address + len(out), 1)) != b"\0":
        out += c
    return out.decode()


def main():
    elf = os.path.join(sys.argv[1], "stage.elf")
    names = sh4_mini.Machine.symbols(elf, os.path.join(read_rows.TOOLS, "sh-elf-nm"))
    table = names["_kui_game_memory_fit_profiles"]
    failed = 0
    for ident in read_rows.PROGRAMS:
        p, data = read_rows.program(ident)
        for product, version, area in [(p["product"], p["version"], p["area"])] + read_rows.ALSO.get(ident, []):
            m = sh4_mini.Machine()
            m.load_elf(elf)
            row = None
            for at in range(table, table + 64 * 44, 44):  # struct kui_game_vga_profile, eleven words
                w = struct.unpack("<11I", m.bytes_at(at, 44))
                if not 0x8CE00000 <= w[0] < 0x8D000000:
                    break
                if (text(m, w[0]), text(m, w[1]), w[3], w[4]) == (product, version, p["size"], p["crc"]) and w[2] & 255 == ord(area):
                    row = at
            if row is None:
                print(f"{product} {version}: NO ROW in this build")
                failed = 1
                continue
            memory = m.map(read_rows.BASE, data)
            named = NAMED.get(ident, p["size"])
            for name in ("tv60", "low_keep", "port_split"):
                m.write(names[f"_native_{name}_profile"], 0, 4)
            m.write(names["_native_vga_profile"], 0, 4)
            m.write(names["_native_memory_fit_profile"], row, 4)
            m.write(names["_exec_bytes"], named, 4)
            m.write(names["_boot_crc"], p["crc"], 4)
            m.map(0x8C00E000, bytes(0x1000))
            m.call(names["_kui_native_vga_handoff"], stack=0x8C00F000)
            wanted = read_rows.patched(data, read_rows.rows(p, data))
            result = "the wanted program" if memory == wanted else "NOTHING WRITTEN" if memory == data else "WRONG"
            failed |= memory != wanted
            print(f"{product} {version}: K-UI names {named} of {p['size']} bytes; after the hand-over: {result}")
    sys.exit("FAIL" if failed else 0)


if __name__ == "__main__":
    main()
