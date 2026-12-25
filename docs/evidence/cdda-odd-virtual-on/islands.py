#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""islands.py ID WINDOW.. : every halfword that reads as a branch into a 12-byte window (hex start), the literal pool
it lies in, and every apparent reference into that pool from outside. Addresses and kinds only."""
import os
sys_path=os.path.dirname(os.path.abspath(__file__))
import sys;sys.dont_write_bytecode=True;sys.path.insert(0,sys_path)
from vo import *
p = P(sys.argv[1]); W = [int(x, 16) for x in sys.argv[2:]]
readers = {}; branches = {}; words = {}
for a in range(B, p.E - 1, 2):
    o = p.w(a); r = load(o, a)
    if r: readers.setdefault(r[1], []).append((r[0], a))
    t = branch(o, a)
    if t: branches.setdefault(t, []).append(a)
    if not a & 3 and a + 4 <= p.E:
        v = p.l(a)
        if v >> 29 in (4, 5) and B <= ((v & 0x1FFFFFFF) | 0x80000000) < p.E: words.setdefault((v & 0x1FFFFFFF) | 0x80000000, []).append(a)
def kind(x): return {k for k, _ in readers.get(x, ())}
def pool(at):
    """nearest RTS/BRA/JMP behind `at` whose pool holds it, as the island proof finds it"""
    t = at - 4
    while t > at - 1024:
        o = p.w(t)
        if o == 0x000B or o >> 12 == 0xA or o & 0xF0FF == 0x402B:
            x = t + 4
            while kind(x) == {'MOV.W'}: x += 2
            split = x
            if x & 3 and p.w(x) in (0, 9) and not kind(x): x += 2
            if not x & 3:
                while kind(x) & {'MOV.L', 'MOVA'} and not kind(x + 2): x += 4
            if at < x: return t, split, x, ('RTS' if o == 0xB else 'BRA' if o >> 12 == 0xA else 'JMP')
            bad = x
        t -= 2
def report(at, depth=0):
    s = '  ' * depth; r = pool(at)
    if not r: print(s + '  %08X: no pool of the proof\'s form holds it; readers of its word: %s' % (at, ', '.join('%s at %08X' % x for x in readers.get(at & ~3, [])) or 'none')); return
    t, split, end, o = r
    print(s + '  %08X lies in the pool %08X-%08X (opened by the %s at %08X; %d halfword constants, then words)' % (at, t + 4, end, o, t, (split - t - 4) // 2))
    print(s + '    its whole word is loaded by: ' + (', '.join('%s at %08X' % x for x in readers.get(at & ~3, [])) or 'nothing'))
    n = 0
    for x in range(t + 2, end, 2):
        inside = lambda a: t + 4 <= a < end
        for k, a in readers.get(x, ()):
            ok = (k == 'MOV.W' and x < split) or (k != 'MOV.W' and x >= split and not x & 3)
            if not ok and not inside(a): print(s + '    refused by: %08X reads as a %s of %08X' % (a, k, x)); n += 1; bad.append((a, depth))
        for a in branches.get(x, ()):
            if not inside(a): print(s + '    refused by: %08X reads as a branch to %08X' % (a, x)); n += 1; bad.append((a, depth))
        for a in words.get(x, ()): print(s + '    refused by: the word at %08X names %08X' % (a, x)); n += 1
    if not n: print(s + '    nothing outside reaches it: the pool is proved data')
for w in W:
    for x in range(w + 2, w + 12, 2):
        for a in branches.get(x, ()):
            if w <= a < w + 12: continue
            print('window %08X: %08X reads as a branch to %08X' % (w, a, x)); bad = []; report(a)
            for d in range(1, 4):
                todo = [q for q, e in bad if e == d - 1]
                for q in sorted(set(todo)): report(q, d)
        for a in words.get(x, ()): print('window %08X: the word at %08X names %08X' % (w, a, x))
