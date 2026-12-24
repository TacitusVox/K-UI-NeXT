# SPDX-License-Identifier: GPL-3.0-only
# Who names an address: aligned literal words equal to it (any of its P0/P1/P2 aliases), the PC-relative loads of
# those words, and BSR/BRA/branches that reach it. Prints addresses and a few opcodes only.
# usage: python3 -I refs.py PROGRAM ADDR [ADDR...]
import os, sys, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sh4 import Image, dis, branch_target, lit_addr
data = open(sys.argv[1], 'rb').read()
img = Image(data); B = img.base
words = {}
for o in range(0, len(data) - 3, 4):
    v = struct.unpack_from('<I', data, o)[0]
    words.setdefault(v & 0x1fffffff, []).append(B + o)
loads = {}
for o in range(0, len(data) - 1, 2):
    pc = B + o; op = struct.unpack_from('<H', data, o)[0]
    if (op >> 12) == 0xd:
        loads.setdefault(lit_addr(pc, op), []).append(pc)
for t in sys.argv[2:]:
    a = int(t, 16)
    ws = words.get(a & 0x1fffffff, [])
    print('== %08x' % a)
    print('words naming it: %d' % len(ws))
    for w in ws[:40]:
        ls = loads.get(w, [])
        print('  word %08x loaded at %s' % (w, ' '.join('%08x' % x for x in ls[:12]) or '-'))
    br = []
    for o in range(0, len(data) - 1, 2):
        pc = B + o
        if branch_target(img, pc) == a: br.append(pc)
    print('branches reaching it: %d' % len(br))
    for pc in br[:40]: print('  %08x: %s' % (pc, dis(img, pc)))
