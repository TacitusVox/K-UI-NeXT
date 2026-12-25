# SPDX-License-Identifier: GPL-3.0-only
# For one program and some functions: the calls each makes, in address order,
# up to its first RTS or a BRA out of it: JSR through a register loaded from a
# PC-relative literal (the literal's value), BSR, and the BRA that leaves.
# Literal words the function loads are passed over, not read as code. At most
# LIMIT calls per function. Addresses only.
# usage: python3 -I calls.py PROGRAM LIMIT FUNC [FUNC...]
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sh4 import Image, lit_addr, branch_target
data = open(sys.argv[1], 'rb').read()
img = Image(data); H = img.h16; W = img.h32
limit = int(sys.argv[2])
for t in sys.argv[3:]:
    f = int(t, 16); pc = f; reg = {}; out = []; pool = set()
    while pc < f + 0x1000 and len(out) < limit:
        if pc in pool: pc += 2; continue
        op = H(pc)
        if op is None: break
        if op >> 12 == 0xd:
            la = lit_addr(pc, op); reg[(op >> 8) & 15] = W(la); pool.update((la, la + 2))
        elif op >> 12 == 0x9:
            pool.add(lit_addr(pc, op))
        if (op & 0xf0ff) == 0x400b:
            r = (op >> 8) & 15
            out.append('%08x: jsr %s' % (pc, ('%08x' % reg[r]) if r in reg else '(computed)'))
        elif op >> 12 == 0xb:
            out.append('%08x: bsr %08x' % (pc, branch_target(img, pc)))
        elif op >> 12 == 0xa:
            b = branch_target(img, pc)
            if b < f or b > pc + 0x200:
                out.append('%08x: bra %08x (leaves)' % (pc, b)); break
        elif op == 0x400e:
            out.append('%08x: ldc r0,sr' % pc)
        if op == 0x000b: break
        pc += 2
    print('== %08x' % f)
    for line in out: print('  ' + line)
