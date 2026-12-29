#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""timer_readers.py : every use of a timer-unit address (FFD80000-FFD8002F) in the full game and in the sample disc, each with
the 24 instructions around it. The full game's uses were read one by one (../cdda-ggx-clock-build/README.md): this shows that the
sample has the same ones and no other. Displacements into constants and stored addresses are masked. B2_CORPUS=<bundle>"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../cdda-unknown-sound-driver-study"))
from prog import P


def uses(name):
    p, out = P(name), []
    for v in range(0xFFD80000, 0xFFD80030):
        for w in p.words(v):
            for a in p.loads(w):
                if not a & 3 and 0x8C01 <= p.r16(a + 2) < 0x8C18:
                    continue                            # the low half of a stored address, not code
                key = []
                for b in range(a - 24, a + 26, 2):
                    h = p.r16(b)
                    key.append(h >> 8 if h >> 12 in (9, 13) or h >> 8 == 0xC7 else h >> 12 if h >> 12 in (10, 11) else h)
                out.append((v, tuple(key), a))
    return out


f, s = uses("ggx"), uses("ggs")
left, pairs = list(f), []
for v, k, a in s:
    hit = [x for x in left if x[0] == v and x[1] == k]
    near = hit or sorted((x for x in left if x[0] == v), key=lambda x: sum(i != j for i, j in zip(x[1], k)))[:1]
    if not near:
        sys.exit("FAILED: %08x reads %08x, which the full game has nowhere" % (a, v))
    left.remove(near[0])
    pairs.append((v, near[0][2], a, sum(i != j for i, j in zip(near[0][1], k))))
for v, a, b, d in pairs:
    print("%08X: full game %08X, sample %08X, %s" % (v, a, b, "the same code" if not d else "%d of 25 instructions differ" % d))
print("full game: %d uses, sample: %d; in the full game alone: %s" % (len(f), len(s), ["%x at %x" % (x[0], x[2]) for x in left] or "none"))
