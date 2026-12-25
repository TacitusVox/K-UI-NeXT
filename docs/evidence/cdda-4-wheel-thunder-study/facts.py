#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""CD music study of cause 2 (4 Wheel Thunder): the program facts the page rests on, looked up in both versions by address.
Prints addresses, constants, counts and file names only. The PAL addresses are the page's; MOVED maps them to the US program.
usage: [B2_CORPUS=...] facts.py 007/4WT.BIN 008/4WT.BIN     with the corpus: also two counts over its 426 discs"""
import os, re, struct, sys
BASE, CUT = 0x8c010000, 32768
pal, usa = (open(p, 'rb').read()[:-CUT] for p in sys.argv[1:3])
# from this PAL address on, the US program lies this much lower (found by matching the two files word by word)
MOVED = [(0x8c010000, 0), (0x8c01a880, 0x18), (0x8c01de3c, 0x28), (0x8c01ead8, 0x20), (0x8c01ec38, 0x24), (0x8c053be4, 0x68),
         (0x8c05bef0, 0x84), (0x8c061c24, 0x8c), (0x8c067ad4, 0xb4), (0x8c06a8d4, 0x94), (0x8c06b3ec, 0xa0), (0x8c08cfc8, 0xb0),
         (0x8c0a3844, 0xbc), (0x8c0a4ecc, 0xd0), (0x8c0ad98c, 0xb4), (0x8c0ad9ec, 0xc0), (0x8c0aef28, 0xc4), (0x8c0b2d80, 0xc0)]
def us(a): return a - [d for at, d in MOVED if at <= (a | 0x80000000) & 0x9fffffff][-1]
def long_(b, a): return struct.unpack_from('<I', b, a - BASE)[0]
class Program:
    def __init__(self, b):
        self.b = b; self.loads, self.branch = {}, {}
        for o in range(0, len(b) - 1, 2):
            w = b[o] | b[o + 1] << 8; pc = BASE + o
            if w >> 12 == 13: self.loads.setdefault(((pc + 4) & ~3) + 4 * (w & 255), []).append(pc)
            if w >> 12 in (10, 11): self.branch.setdefault(pc + 4 + 2 * ((w & 0xfff) - ((w & 0x800) << 1)), []).append(pc)
        self.words = {}
        for o in range(0, len(b) - 3, 4): self.words.setdefault(struct.unpack_from('<I', b, o)[0] & 0x1fffffff, []).append(BASE + o)
    def users(self, a):   # loads of the words that name a, and direct branches to it
        return sorted(p for w in self.words.get(a & 0x1fffffff, []) for p in self.loads.get(w, [])) + sorted(self.branch.get(a, []))
P, U = Program(pal), Program(usa)
same = moved = total = 0
for k, (at, d) in enumerate(MOVED):
    stop = MOVED[k + 1][0] if k + 1 < len(MOVED) else BASE + len(pal)
    for a in range(at, stop - 3, 4):
        if a - d - BASE + 4 > len(usa): break
        x, y = long_(pal, a), long_(usa, a - d); total += 1; same += x == y
        moved += x != y and x >> 24 & 0x1f == 0xc and y >> 24 & 0x1f == 0xc and 0 <= x - y <= 0x200
print('the two versions, word for word: %d of %d equal, %d more differ only by a moved address, %d differ' % (same, total, moved, total - same - moved))
def show(what, a, b=None):
    b = us(a) if b is None else b
    print('%-58s PAL %08X used at %s | US %08X used at %s' % (what, a, ' '.join('%08X' % p for p in P.users(a)) or '-', b, ' '.join('%08X' % p for p in U.users(b)) or '-'))
show('heap start routine (the second use is never reached)', 0x8c015d64)
show('controller set-up routine', 0x8c01b194); show("the SDK's upper controller routine", 0x8c0b6cf4)
show("the heap's initializer", 0x8c0b8170); show('exit to the console menu', 0x8c0ba630, 0x8c0ba570)
show("the game's shutdown", 0x8c01128e); show('choice of the sound driver', 0x8c095304)
show('sound bank loader', 0x8c01b954); show('CD play call of the disc library', 0x8c0b6a64); show('movie player', 0x8c01d9f6)
show("the controller's receive cell", 0x8c186108, 0x8c186048); show("the controller's send cell", 0x8c18610c, 0x8c18604c)
for what, a, b in (('pool start less program end', 0x8c01aa50, 0x8c01aa38), ('pool size plus program end', 0x8c01aa54, 0x8c01aa3c)):
    print('%-58s PAL %08X at %08X, loaded %d time | US %08X at %08X, loaded %d time' % (what, long_(pal, a), a, len(P.loads.get(a, [])), long_(usa, b), b, len(U.loads.get(b, []))))
print('words naming the serial port, and their loads:')
for n, q in (('PAL', P), ('US', U)):
    print('  ' + n, ' '.join('%08X=%08X(%s)' % (w, v, ' '.join('%08X' % p for p in q.loads.get(w, [])) or 'no load') for v in range(0xffe80000, 0xffe80028, 4) for w in q.words.get(v & 0x1fffffff, []) if long_(q.b, w) == v) or '-')
def loaded(q, lo, hi): return sorted('%08X=%08X' % (w, long_(q.b, w)) for v in range(lo, hi, 4) for w in q.words.get(v, []) if long_(q.b, w) >> 29 in (0, 4, 5) and q.loads.get(w))
print("disc drive registers (A05F7000 to A05F74FF) whose address the code loads: PAL %s | US %s" % tuple(' '.join(loaded(q, 0x005f7000, 0x005f7500)) or 'none' for q in (P, U)))
print("the console's disc call (word 8C0000BC), loads: PAL %d | US %d" % tuple(sum(len(q.loads.get(w, [])) for w in q.words.get(0x0c0000bc, [])) for q in (P, U)))
print('files named in the program:', ', '.join(sorted({m.group().decode() for m in re.finditer(rb'[A-Za-z0-9_\\]+\.(?:SFD|DRV|drv|A|a)\b(?=\0)', pal)})))
print("memory requests whose size is a constant in the program (PAL):"); fixed = 0
for name, a in (('VertexBuffer', 0x8c016814), ('TextureWork', 0x8c016824), ('Quadtree Vertices Array', 0x8c025e9c), ('Quadtree Faces Array', 0x8c025ea4), ('Quadtree Nodes Array', 0x8c025eac),
                ('Quadtree Face Refs Array', 0x8c025eb4), ('Quadtree IFaceNCache Array', 0x8c025ec0), ('Tab Matrix', 0x8c02a590), ('Tab Blocs Render', 0x8c037684), ('Tab Blocs Render Data', 0x8c037694)):
    v = long_(pal, a); fixed += v; print('  %-28s %9d bytes (at %08X)' % (name, v, a))
replay = long_(pal, 0x8c02dc54); print('  %-28s %9d bytes (12 of %d, at 8C02DC54)' % ('replay buffers', 12 * replay, replay)); fixed += 12 * replay
# the other blocks that start-up asks for, as the start-up model logs them (step model): the controller's two and eight more
start = 2 * 0xc000 + 4 * 0x25c + 0x10000 + 0x10400 + 0x84000 + 0x1374 + 0x1610; print('  %-28s %9d bytes' % ('other start-up blocks', start)); fixed += start
pool = 0x8cfc7940 - (BASE + len(pal)); print("  together %d of the pool's %d bytes, %d left; the reader takes 290,816" % (fixed, pool, pool - fixed))
if os.environ.get('B2_CORPUS'):   # two counts over the corpus: file names, and what the last 32,768 bytes of each program open with
    games = os.path.join(os.environ['B2_CORPUS'], 'games'); both, ends, discs = [], [], sorted(os.listdir(games))
    for d in discs:
        names = {f.upper() for _, _, files in os.walk(os.path.join(games, d)) for f in files}
        if any('AUDIO64' in n for n in names) and any('MANATEE2' in n for n in names): both.append(d.split('-')[0])
        for f in os.listdir(os.path.join(games, d)):
            if f.upper().endswith('.BIN') and f.upper() != 'IP.BIN' and os.path.getsize(os.path.join(games, d, f)) > CUT:
                with open(os.path.join(games, d, f), 'rb') as x:
                    x.seek(-CUT, 2)
                    if x.read(15) == b'SEGA SEGAKATANA': ends.append(d.split('-')[0])
    print('discs of the corpus with both an AUDIO64 and a MANATEE2 driver file: %d of %d: %s' % (len(both), len(discs), ' '.join(both)))
    print('programs whose last 32,768 bytes open with a boot-sector header: %d: %s' % (len(ends), ' '.join(ends)))
