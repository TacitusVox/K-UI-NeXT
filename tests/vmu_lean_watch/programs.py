# SPDX-License-Identifier: GPL-3.0-only
"""What the test needs from a game's program, as counts only. Programs stay
private and are read in place. Usage: programs.py 1ST_READ.BIN..."""
import struct, sys, zlib
import numpy as np
UBC = {0xFF200000, 0xFF200004, 0xFF200008, 0xFF20000C, 0xFF200010, 0xFF200014, 0xFF200018, 0xFF20001C, 0xFF200020}
for path in sys.argv[1:]:
    data = open(path, "rb").read(); words = np.frombuffer(data[: len(data) // 4 * 4], dtype="<u4")
    half = np.frombuffer(data[: len(data) // 2 * 2], dtype="<u2")
    chip = words[(words & 0x1FFFFC00) == 0x005F6C00]
    other = sorted({int(w) for w in chip if int(w) >> 29 not in (5,)})
    # The start-up sequence of a status read: the chip's registers by name
    seen = sorted({int(w) & 0xFF for w in chip if int(w) >> 29 == 5})
    w = words; copy = np.nonzero((w[:-2] == 0xA0001000) & (w[1:-1] == 0x8C001000) & (w[2:] == 0xC00))[0]
    print(f"{path.split('/')[-2]} CRC-32 {zlib.crc32(data):08X}: chip registers through A05F6Cxx: {' '.join('%02X' % s for s in seen)}"
          f" ({sum(1 for c in chip if int(c) >> 29 == 5)} constants), through another view: {len(other)};"
          f" debug-unit registers: {sum(1 for x in words if int(x) in UBC) if False else int(np.isin(words, list(UBC)).sum())};"
          f" copy routine found by the launch stage's rule: {len(copy)}; loads 8C0000BC: {int((words == 0x8C0000BC).sum())}")
