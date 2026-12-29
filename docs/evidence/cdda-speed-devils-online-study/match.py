#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Speed Devils Online study: which routines are the same in two programs. For each named routine of A it finds the
best place in B: instructions compared one by one, with the literals a PC-relative load names and branch distances
left out (they move with the link). Reads the owner's private files in place; prints names, addresses and counts.
usage: python3 -I match.py LAUNCHER_FILES BUNDLE_GAMES"""
import glob, os, struct, sys
LF, G = sys.argv[1], sys.argv[2]
def disc(i): return glob.glob(os.path.join(G, i + '-*', '1ST_READ.BIN'))[0]
P = {'SDO launcher': LF + '/sdo/1ST_READ.BIN', 'SDO.BIN': LF + '/sdo/SDO.BIN', 'Rogue Spear (E) launcher': disc('1326'),
     'Looney Tunes (E) launcher': LF + '/lt/1ST_READ.BIN', 'Looney Tunes FMV.BIN': LF + '/lt3/FMV.BIN',
     'Looney Tunes SPACERACE.BIN': LF + '/lt/SPACERACE.BIN', 'POD SpeedZone (US)': disc('859'), 'Speed Devils (US)': disc('1220')}
D = {k: open(p, 'rb').read() for k, p in P.items()}
BASE = 0x8c010000
def norm(b, o, n):
    r = []
    for (op,) in struct.iter_unpack('<H', b[o:o + n]):
        k = op & 0xf000
        r.append(op & 0xff00 if k in (0xd000, 0x9000) or op & 0xff00 == 0xc700 else k if k in (0xa000, 0xb000) else op)
    return r
def best(a, at, n, b):
    x, first, top = D[a], None, (0, 0)
    want = norm(x, at - BASE, n); y = D[b]; key = want[0]
    for o in range(0, len(y) - n, 2):
        op = y[o] | y[o + 1] << 8
        if op != key and not (op & 0xff00 == key and key & 0xf000 in (0xd000, 0x9000)): continue
        same = sum(p == q for p, q in zip(want, norm(y, o, n)))
        if same > top[0]: top = (same, BASE + o)
    return top + (len(want),)
def table(title, a, rows, others):
    print(title)
    for name, at, n in rows:
        print('  %-44s %08X  ' % (name, at) + '; '.join('%s %08X %d of %d' % ((o,) + (lambda t: (t[1], t[0], t[2]))(best(a, at, n, o))) for o in others))
table('The launcher against the other launchers', 'SDO launcher',
      [('start another program (the hand-over)', 0x8c01c40a, 0x32a), ('write the command text and the flag byte', 0x8c07ed20, 0x50),
       ('write the first audio track', 0x8c07ed72, 0x1a), ('choose the program named in the script', 0x8c01ca44, 0x4c)],
      ['Rogue Spear (E) launcher', 'Looney Tunes (E) launcher', 'Looney Tunes FMV.BIN'])
table('SDO.BIN\'s SDK parts against three games', 'SDO.BIN',
      [('hardware start-up', 0x8c13a9f0, 0x28), ('interrupt table installer', 0x8c13b164, 0x60),
       ('controller start-up, upper wrapper', 0x8c13761c, 0x40), ('controller shut-down', 0x8c137b3c, 0x40),
       ('timer library', 0x8c139850, 0x60)],
      ['POD SpeedZone (US)', 'Looney Tunes SPACERACE.BIN', 'Speed Devils (US)'])
