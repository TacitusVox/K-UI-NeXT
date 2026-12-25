#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""How much of the two programs' code is the same, apart from addresses.

usage: python3 -I twins.py CORPUS        (CORPUS has games/; the programs are read in place)

A window of 24 instructions of the US program is looked for in the European one. Before that, everything that moves
with the addresses is taken out of both: the distance of a branch or of a load from the program counter, and each
aligned word that holds an address inside the program or its variables. A window counts when it is found exactly
once. Windows next to each other with the same shift make a piece. It prints counts, addresses and shifts only."""
import bisect
import collections
import os
import struct
import sys

BASE, WINDOW = 0x8C010000, 24
GAMES = os.path.join(sys.argv[1], 'games')


def load(number, size):
    folder = [d for d in os.listdir(GAMES) if d.startswith(number + '-')]
    assert len(folder) == 1
    data = open(os.path.join(GAMES, folder[0], '1ST_READ.BIN'), 'rb').read()
    assert len(data) == size
    return data


def without_addresses(data):
    half = struct.unpack('<%dH' % (len(data) // 2), data[:len(data) & ~1])
    out = []
    for op in half:
        top = op >> 12
        if top in (0x9, 0xD) or op & 0xFF00 == 0xC700:
            out.append(op & 0xFF00)
        elif top in (0xA, 0xB):
            out.append(op & 0xF000)
        else:
            out.append(op)
    for k in range(0, len(half) - 1, 2):
        if 0x8C010000 <= half[k] | half[k + 1] << 16 < 0x8C370000:
            out[k] = out[k + 1] = 0xFFFF
    return out


us, eu = load('1314', 2401060), load('1393', 2399460)
a, b = without_addresses(us), without_addresses(eu)
where = collections.defaultdict(list)
for k in range(0, len(b) - WINDOW, 2):
    where[tuple(b[k:k + WINDOW])].append(k)
pieces, now = [], None
for k in range(0, len(a) - WINDOW, 2):
    hit = where.get(tuple(a[k:k + WINDOW]))
    if not hit or len(hit) != 1:
        continue
    shift = hit[0] - k
    if now and now[2] == shift and k - now[1] < 4096:
        now[1] = k
    else:
        if now:
            pieces.append(now)
        now = [k, k, shift]
pieces.append(now)
pieces = [(BASE + 2 * s, BASE + 2 * (e + WINDOW), 2 * d) for s, e, d in pieces if e - s >= 32]
print('%d pieces of the US program found once in the European one; shifts from %+d to %+d bytes'
      % (len(pieces), max(p[2] for p in pieces), min(p[2] for p in pieces)))


def share(name, low, high):
    """The pieces in one part: how much of it they cover, how much inside them still differs, and the gaps."""
    covered = other = 0
    at, gaps = low, []
    for start, end, shift in pieces:
        start, end = max(start, at), min(end, high)
        if end <= start:
            continue
        if start > at:
            gaps.append(start - at)
        for x in range((start - BASE) // 2, (end - BASE) // 2):
            y = x + shift // 2
            covered += 2
            other += 2 * (y >= len(b) or a[x] != b[y])
        at = end
    if high > at:
        gaps.append(high - at)
    print('  %s, %08X-%08X: %d bytes, %.1f%% in such pieces; inside them %d bytes differ, not counting addresses; '
          '%d gaps, the largest %d bytes' % (name, low, high, high - low, 100 * covered / (high - low), other,
                                            len(gaps), max(gaps)))


share("the game's own code", 0x8C010000, 0x8C0CDC8C)
share('the libraries and their tables', 0x8C1EB2F4, 0x8C25A324)
starts = [p[0] for p in pieces]
for name, one, two in (('the borrowed call', 0x8C0B32A4, 0x8C0B2C74), ('the card number', 0x8C0BDE54, 0x8C0BD880),
                       ('the sound slot limit', 0x8C0B9CD0, 0x8C0B96FC),
                       ("the word at the program's end", 0x8C24CD2C, 0x8C24C6EC)):
    p = pieces[bisect.bisect_right(starts, one) - 1]
    assert p[0] <= one < p[1] and one + p[2] == two, name
    print('  %s: US %08X, Europe %08X, by the piece %08X-%08X' % (name, one, two, p[0], p[1]))
