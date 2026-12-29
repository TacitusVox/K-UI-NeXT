#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The memory each game asks its pool for to play a movie, its largest request.

usage: python3 -I movie_work.py TREE CORPUS

Both games play their movies with the same Sega library, which works out its
own work area from five numbers. This runs that routine of each game, with the
numbers the game gives it, in TREE/tests/sh4_mini.py. The interpreter has no
divide steps, so the compiler's own signed divide (R0 = R1 / R0) is worked out
here. Sizes only.
"""
import glob
import struct
import sys

TREE, CORPUS = sys.argv[1:3]
sys.path.insert(0, TREE + "/tests")
import sh4_mini  # noqa: E402

BASE = 0x8C010000


class Machine(sh4_mini.Machine):
    def step(self):
        head = [self.read_code(self.pc + 2 * i) for i in (0, 1, 3, 4, 5)] if self.pc != self.RETURN else []
        if head == [0x2008, 0x2F26, 0x2F36, 0xE200, 0x2127]:  # TST R0,R0 ... DIV0S R2,R1: the divide
            a, b = (v - (1 << 32) if v >> 31 else v for v in (self.r[1], self.r[0]))
            self.r[0] = (abs(a) // abs(b) * (1 if (a < 0) == (b < 0) else -1)) & 0xFFFFFFFF
            self.pc = self.pr
        else:
            super().step()


# id, the routine, the pool's bytes beside the reader (outputs/records.txt),
# and the games' own numbers: kind of file, bits a second, width, height, frames
GAMES = (("714", 0x8C0945C6, 9459, (1,), None),
         ("1108", 0x8C0EB12A, 8199, None, 0x8C0BFCD0))
for name, routine, pool, kinds, table in GAMES:
    image = open(glob.glob("%s/games/%s-*/1ST_READ.BIN" % (CORPUS, name))[0], "rb").read()
    if table:  # the kind of each movie, from the game's table: small numbers up to the first that is none
        kinds, at = [], table - BASE
        while len(kinds) < 32 and struct.unpack_from("<I", image, at)[0] < 8:
            kinds.append(struct.unpack_from("<I", image, at)[0])
            at += 4
    for kind in sorted(set(kinds)):
        m = Machine()
        m.map(BASE, image)
        m.map(0x8C00E000, bytes(0x1000))
        m.write(0x8C00E800, 3, 4)  # the fifth number goes on the stack
        size = m.call(routine, kind, 0x384000, 640, 480, stack=0x8C00E800)
        print("%s: kind %d, 3686400 bits a second, 640 x 480, 3 frames: %d bytes (%d KiB), %.0f%% of the %d KiB beside the reader"
              % (name, kind, size, size // 1024, 100.0 * size / 1024 / pool, pool))
