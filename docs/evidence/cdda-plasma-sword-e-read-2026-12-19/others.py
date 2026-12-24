# SPDX-License-Identifier: GPL-3.0-only
# Plasma Sword (E): every call of the shut-down 8c863728, and the next two
# calls its caller makes after it (by flow.walk from the call), so that a
# shut-down followed by the start-up again can be told from one followed by
# something else. Also every call of the start-up 8c8635e0. Addresses only.
# usage: python3 -I -B others.py PROGRAM
import os, sys, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sh4 import Image, lit_addr, branch_target
from flow import walk
data = open(sys.argv[1], 'rb').read(); img = Image(data); B = img.base; H = img.h16; W = img.h32
for t in (0x8c863728, 0x8c8635e0):
    sites = []
    for o in range(0, len(data) - 1, 2):
        pc = B + o; op = H(pc)
        if op >> 12 == 0xb and branch_target(img, pc) == t: sites.append(pc)
        if op >> 12 == 0xd and W(lit_addr(pc, op)) == t:
            for q in range(pc + 2, pc + 16, 2):
                if (H(q) & 0xf0ff) in (0x400b, 0x402b) and (H(q) >> 8) & 15 == (op >> 8) & 15: sites.append(q); break
    print('== calls of %08x: %d' % (t, len(sites)))
    for s in sites:
        if H(s) & 0xf0ff == 0x402b:
            print('  %08x (a tail jump: the caller\'s caller goes on)' % s); continue
        calls, _, _, _ = walk(img, s + 4)
        nxt = ['%s %s' % (k, '%08x' % x if x else '(computed)') for _, k, x in calls[:2]]
        print('  %08x (%s); next: %s' % (s, 'jmp' if H(s) & 0xf0ff == 0x402b else 'call', ', '.join(nxt) or 'returns'))
