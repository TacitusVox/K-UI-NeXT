#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Pool bytes the Capcom logo needs, against what each disc has.

Sizes only; no game bytes. The allocator (8C8C5D92 in Plasma Sword U) gives a
request of n bytes floor((n+31)/32)+1 units of 32 bytes. The logo loads each
of its seven files whole (sectors*2048+8), then copies two parts out of each,
a texture list and a model. All 21 blocks are held together.

With a folder argument it reads the real .NJ files and gives exact numbers.
"""
import os, struct, sys
FILES = [45612, 16208, 8084, 18328, 7084, 45612, 376]
ROOM = {"trial": 289504, "J": 289248, "US": 289216, "Europe": 284384}
SMALL = 96                      # the 48-byte block, if it is held then
STEP = 4 * 0x1000               # one 4 KiB step off the drawing list
unit = lambda n: ((n + 31) // 32 + 1) * 32
raw = sum(unit((s + 2047) // 2048 * 2048 + 8) for s in FILES)
print(f"whole files: {raw:,}")
if len(sys.argv) > 1:
    parts = []
    for i in range(7):
        b = open(os.path.join(sys.argv[1], f"CAPLOGO{i:02d}.NJ"), "rb").read()
        assert len(b) == FILES[i], (i, len(b))
        o = 0
        while o + 8 <= len(b):
            tag, n = b[o:o + 4], struct.unpack_from("<I", b, o + 4)[0]
            if tag != b"POF0" and n:
                parts.append((i, tag.decode("latin1"), n))
            o += 8 + n
    for p in parts:
        print("  part", *p, "->", unit(p[2]))
    need = raw + sum(unit(p[2]) for p in parts)
    span = (need, need + SMALL)
else:
    # Not known without the files: P, the pointer lists' bytes (not copied),
    # and R, the rounding up to 32 of 14 parts (0 to 28 each).
    base = raw + sum(FILES) - 7 * 4 * 8 + 14 * 32
    print(f"need = {base:,} + R - P, and {SMALL} more with the small block")
    span = None
for name, room in ROOM.items():
    if span:
        print(f"{name:7} room {room:,}: {room - span[1]:+,} to {room - span[0]:+,}; "
              f"two steps more: {room + 2 * STEP - span[1]:+,}")
    else:
        print(f"{name:7} room {room:,}: short if P - R < {base + SMALL - room}; "
              f"with two steps more, left at worst {room + 2*STEP - base - SMALL - 14*28:,}")
