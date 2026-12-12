# SPDX-License-Identifier: GPL-3.0-only
"""Early-SDK study, question 1: two facts the reader's live checks depend on, read in the 41 early programs.

1. The lock cell. Every word that holds the lock cell's address (any alias), every PC-relative load of such a
   word, and whether one of the next five instructions stores through that register (MOV.L Rm,@Rn). A store
   would be a start-up normalizer like pd 1.46's EARLY_P2 one; none means the cell keeps the image's cached
   pointer, lock cell + 4.
2. The "zero" field. pd 1.50's live check expects manager+0x10C4 to be zero. For the early driver the -8
   shift predicts 0x10BC. Prints the classes of the three instructions after each MOV.W of 0x10BC within
   0x2000 bytes of an early program's submit site, and of 0x10C4 in one pd 1.50 program (the first in corpus
   order) around its submit site, so the two use patterns can be compared.
Prints ids, counts and instruction classes only, never program bytes.

usage: python3 -I field_uses.py GAMES_DIR DRIVER.json"""
import collections, json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from shlib import LOAD, REPO, u16, u32, corpus, loads_of

games, driver = sys.argv[1:3]
paths, meta = corpus(games)
drv = json.load(open(driver))
banners = json.load(open(os.path.join(REPO, 'docs/evidence/cdda-coverage-plan-2026-12-09/banners.json')))


def pd(k):
    v = banners.get(k, {}).get('pd')
    return v[0].split()[0] if v else '-'


def pcw(b, at):
    op = u16(b, at)
    if op & 0xf000 != 0x9000:
        return None
    lit = at + 4 + 2 * (op & 255)
    return ((op >> 8) & 15, u16(b, lit)) if lit + 2 <= len(b) else None


def kind(w):
    t = w >> 12
    if t == 0 and w & 15 == 0xe:
        return 'mov.l @(r0,Rm),Rn'
    if t == 0 and w & 15 == 0x6:
        return 'mov.l Rm,@(r0,Rn)'
    if t == 0 and w & 15 == 0xc:
        return 'mov.b @(r0,Rm),Rn'
    if t == 0 and w & 15 == 0x4:
        return 'mov.b Rm,@(r0,Rn)'
    if t == 0xe:
        return 'mov #imm,Rn'
    if t == 6 and w & 15 == 2:
        return 'mov.l @Rm,Rn'
    if t == 8:
        return 'branch-or-cmp %02x' % (w >> 8)
    return 'class %x' % t


def uses(b, value, lo, hi):
    out = collections.Counter()
    for x in range(lo, hi, 2):
        p = pcw(b, x)
        if p and p[1] == value:
            out[tuple(kind(u16(b, x + 2 + 2 * i)) for i in range(3))] += 1
    return out


print('## 1. The lock cell: (pd, words holding it, loads, loads followed by a store through the register)')
c = collections.Counter()
for k in sorted(drv):
    r = drv[k]
    if not r['windows']:
        continue
    b = open(paths[k], 'rb').read()
    lock = int(r['windows'][0]['lock'], 16) & 0x1fffffff
    words = [a for a in range(0, len(b) - 3, 4) if u32(b, a) & 0x1fffffff == lock]
    loads = stores = 0
    for a in words:
        for at, n in loads_of(b, a):
            loads += 1
            if any((u16(b, x) & 0xf00f) == 0x2002 and (u16(b, x) >> 8 & 15) == n for x in range(at + 2, at + 12, 2)):
                stores += 1
    c[(pd(k), len(words), loads, stores)] += 1
for key, v in sorted(c.items()):
    print('  %2d %s' % (v, key))

print()
print('## 2. The zero field: the three instructions after each MOV.W of the offset, by class')
early = collections.Counter()
for k in sorted(drv):
    r = drv[k]
    if not r['windows']:
        continue
    b = open(paths[k], 'rb').read()
    at = int(r['windows'][0]['submit'], 16) - LOAD
    early[tuple(sorted(uses(b, 0x10bc, max(0, at - 0x2000), min(len(b), at + 0x2000)).items()))] += 1
for key, v in early.items():
    print('  early, 0x10BC: %d programs with the same pattern set:' % v)
    for seq, n in key:
        print('     %d %s' % (n, seq))
UNIFORM = bytes.fromhex('2890e2633e02c6122990e263')   # the pd 1.50 submit window's six words
for k in sorted(paths):
    if pd(k) != '1.50':
        continue
    b = open(paths[k], 'rb').read()
    at = b.find(UNIFORM)
    if at < 0:
        continue
    print('  pd 1.50, 0x10C4, %s (submit %08x):' % (k, LOAD + at))
    for seq, n in sorted(uses(b, 0x10c4, max(0, at - 0x2000), min(len(b), at + 0x2000)).items()):
        print('     %d %s' % (n, seq))
    break
