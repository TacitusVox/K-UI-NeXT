#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The saved Championship Surfer reports against part 4 of docs/wince-sofdec-window-spec.md.
usage: result.py STREAM.TXT [SLOT.txt]   (a returned report file; SLOT.txt: write slot 21's text there)"""
import sys
data = open(sys.argv[1], "rb").read()
def slot(n): return data[512 * (1 + 3 * n):512 * (4 + 3 * n)].decode("ascii")
def rows(n):
    t = slot(n)
    assert t.rstrip().endswith("END REPORT")
    return t.split("BUILD ")[1].split()[0], {k: [int(v, 16) for v in l.split()[1:]] for l in t.splitlines() for k in l.split()[:1] if k in ("D", "R", "RR")}
BLOCK, SLOW, LOSS, READ = .352, .33, 1.05, 32 * 2352 / 512      # the study's costs (wince-sofdec-study/counters.py)
MOVIES = 3284 + 2349 + 27135                                   # sectors of Mattel, Krome and the live intro
out = []
for n in (19, 20, 21):
    build, r = rows(n); d, c, x = r["D"], r["R"], r["RR"]
    blocks, lost, slow, slowlost = c[0], c[4], x[4], x[5]
    out.append((build, blocks, slow, 100 * slow / blocks, lost, 1000 * lost / blocks, 1000 * (lost - slowlost) / (blocks - slow), 1000 * slowlost / slow,
                c[1], c[5], d[1], d[1] - MOVIES, d[2], d[3], d[5], READ * (BLOCK + SLOW * slow / blocks + LOSS * lost / blocks)))
names = ("reader", "blocks", "blocks at half speed", "  share, %", "lost bytes", "  per 1,000 blocks", "  at full speed", "  at half speed", "polled blocks", "CRC errors",
         "sectors read", "  beyond the three movies", "last sector", "drive error", "pending", "card time of a 64 KiB read, ms [computed]")
for i, name in enumerate(names):
    print("%-42s" % name + "".join("%15s" % (("%.1f" % o[i]) if isinstance(o[i], float) else o[i]) for o in out))
if len(sys.argv) > 2: open(sys.argv[2], "w").write("\n".join(l.rstrip() for l in slot(21).splitlines()) + "\n")
