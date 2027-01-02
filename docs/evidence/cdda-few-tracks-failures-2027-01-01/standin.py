#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Stand-ins for files that are not on hand, so that NFL Blitz 2001 and NBA Showtime get past their first pictures.

usage: standin.py IN.disc OUT.disc NEW_DIRECTORY
A picture (.PVR, .WMS) becomes a header that the game's loader accepts, with zeros behind it. A sound index (.BNK)
with a .KAT of the same name becomes zeros with the flag "has a .KAT" and the bank's name. Sizes are those of the
inventory. Nothing in here comes from a game's files."""
import os, struct, sys

source, target, folder = sys.argv[1:4]
lines = open(source).read().splitlines()
names = {line.split()[0] for line in lines if line.strip()}


def size(room):
    w = h = 8
    while True:
        if w <= h and w < 1024 and w * h * 4 <= room:
            w *= 2
        elif h < 1024 and w * h * 4 <= room:
            h *= 2
        else:
            return w, h


with open(target, 'w') as out:
    for line in lines:
        p = line.split()
        if len(p) == 3 and p[0][-4:] in ('.PVR', '.WMS', '.BNK'):
            stem, kind, n = os.path.basename(p[0])[:-4], p[0][-4:], int(p[2])
            head = None
            if kind == '.PVR':
                head = b'PVRT' + struct.pack('<IBBHHH', n - 8, 1, 1, 0, *size(max(n - 16, 128)))
            elif kind == '.WMS':
                head = struct.pack('<10I', 0x8005, 0, 0, 0, *size(max(n - 40, 128)), 0, 0, 0, 10)
            elif p[0][:-4] + '.KAT' in names:
                head = bytes((0, 0, 1, 0)) + stem.encode()
            if head:
                f = os.path.abspath(os.path.join(folder, p[0]))
                os.makedirs(os.path.dirname(f), exist_ok=True)
                with open(f, 'xb') as o:
                    o.write((head + bytes(n))[:n])
                line += ' ' + f
        print(line, file=out)
