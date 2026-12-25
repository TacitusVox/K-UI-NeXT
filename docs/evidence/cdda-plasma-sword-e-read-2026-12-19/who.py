# SPDX-License-Identifier: GPL-3.0-only
# For an address in code: the nearest function entry before it whose walk
# (flow.walk) reaches it, then that entry's callers, up LEVELS levels. An
# entry is an address some literal word names or some BSR/BRA reaches.
# Prints addresses only.
# usage: python3 -I -B who.py PROGRAM LEVELS ADDR [ADDR...]
import os, sys, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sh4 import Image, lit_addr, branch_target
from flow import walk
data = open(sys.argv[1], 'rb').read(); img = Image(data); B = img.base
named = {}
for o in range(0, len(data) - 3, 4):
    v = struct.unpack_from('<I', data, o)[0]
    if v & 1 == 0 and img.inside(v, 2): named.setdefault(v, []).append(B + o)
loads = {}
for o in range(0, len(data) - 1, 2):
    pc = B + o; op = struct.unpack_from('<H', data, o)[0]
    if op >> 12 == 0xd: loads.setdefault(lit_addr(pc, op), []).append(pc)
    t = branch_target(img, pc)
    if t is not None and op >> 12 in (0xa, 0xb): named.setdefault(t, []).append(pc)
def entry_of(a):
    for c in range(a, a - 0x2000, -2):
        if c in named and a in walk(img, c)[3]: return c
    return None
def callers(f):
    out = []
    for w in named.get(f, []):
        op = img.h16(w)
        if w & 3 == 0 and w in loads: out += [('load', p) for p in loads[w]]
        elif op is not None and op >> 12 in (0xa, 0xb) and branch_target(img, w) == f: out.append(('bsr' if op >> 12 == 0xb else 'bra', w))
    return out
levels = int(sys.argv[2])
for t in sys.argv[3:]:
    a = int(t, 16); front = [a]
    print('== %08x' % a)
    for lv in range(levels):
        nxt = []
        for x in front:
            f = entry_of(x)
            if f is None: print('  ' * (lv + 1) + '%08x: no entry found' % x); continue
            cs = callers(f)
            print('  ' * (lv + 1) + '%08x is in %08x; %d callers: %s' % (x, f, len(cs), ' '.join('%s@%08x' % c for c in cs[:8])))
            nxt += [p for _, p in cs[:8]]
        front = nxt
