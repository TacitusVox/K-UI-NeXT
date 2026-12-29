# SPDX-License-Identifier: GPL-3.0-only
"""How high Mortal Kombat Gold's fixed memory reaches: its regions, and the movie player's own size function.

usage: B2_CORPUS=DIR python3 memory.py

The start-up routine (V1.006: 8C0619C0) adds fixed sizes to the end of the program; they are listed here.
The movie player asks 8C011426 how much it needs, with the arguments of 8C05E8E0; that code runs on
tests/sh4_mini.py, with the compiler's divide answered here. Prints addresses only.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.dont_write_bytecode = True
import mk_rows  # noqa: E402

SIZES = [0x2000, 0x4000, 0xD800, 0x7800, 0xD2800, 0x90000, 0x90000, 0x90000, 0x90000, 0x1D800, 0x11800, 0x43800,
         0xAB000, 0x100200, 0x100200]
LARGEST_FILE = 1048672  # any .IMG; the .KAT banks go to sound memory
PROGRAMS = {"758-T-9701N-MORTAL-KOMBAT-GOLD": (0x8C050BCC, 0x8C176FE4, 20732),
            "759-T-9701N-MORTAL-KOMBAT-GOLD": (0x8C05059C, 0x8C17535C, 20668),
            "757-T9701D-MORTAL-KOMBAT-GOLD": (0x8C050BCC, 0x8C1774A4, 20732)}
PLACE = 0x8CDB9000


def signed(v):
    return v - (1 << 32) if v >> 31 else v


def movie(data, divide):
    m = mk_rows.read_test.Machine()
    m.map(mk_rows.read_rows.BASE, data)
    m.map(0x8C00E000, bytes(0x1100))

    def quotient():
        a, b = signed(m.r[1]), signed(m.r[0])
        m.r[0] = (abs(a) // abs(b) * (1 if (a < 0) == (b < 0) else -1)) & 0xFFFFFFFF

    m.hooks = {divide: quotient}
    m.r[15] = 0x8C00EFFC
    m.write(m.r[15], 3, 4)
    m.r[4:8] = [1, 0x384000, 320, 480]
    m.pr, m.pc = 0x8C00E000, 0x8C011426
    while m.pc != 0x8C00E000:
        m.step()
    return m.r[0]


for ident, (end_cell, divide, driver) in PROGRAMS.items():
    _, data = mk_rows.read_rows.program(ident)
    end = mk_rows.read_rows.word(data, end_cell)
    at = (((end + 0x20000) | 0x80000000) & ~31) + 32
    cells = [at]
    for size in SIZES:
        cells.append(cells[-1] + size)
    files, second, scratch = cells[-3:]
    work = movie(data, divide)
    tops = {"a file in the first 1 MiB region": files + LARGEST_FILE, "a file in the second": second + LARGEST_FILE,
            "the sound driver in the scratch buffer": scratch + (driver + 2047) // 2048 * 2048 + 2048,
            "a movie, from the first region up": files + work}
    print(f"{ident}: program ends {end:08X}; the last three regions start at {files:08X}, {second:08X}, {scratch:08X}")
    print(f"  movie player: {work} bytes")
    for name, top in tops.items():
        print(f"  {name}: up to {top:08X}")
    print(f"  highest {max(tops.values()):08X}; below the reader's place at {PLACE:08X}: {(PLACE - max(tops.values())) // 1024} KiB")
