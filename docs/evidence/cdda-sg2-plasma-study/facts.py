# SPDX-License-Identifier: GPL-3.0-only
# Star Gladiator 2 / Plasma Sword: the facts design M's edits and row rest on,
# checked in one program, read in place. Prints addresses and yes/no only.
#  1. The SDK initializer's first six instructions have DIRECT32's roles (the
#     restart handler's replay, docs/cdda-f1-later-round-2b-spec.md 3.4), and
#     its tail branch to the release.
#  2. Both loads of the end-word literal feed only the pool computation: one
#     is read for its segment bits (the top), one for the begin.
#  3. The begin the start-up keeps on its stack (@(12,r15)) is not read
#     again before the function returns.
#  4. Optional (Plasma Sword E): every path through the 50/60 Hz screen
#     reaches the first start-up call; main runs the screen, the shut-down
#     and the main set-up in that order with no branch between; the shut-down's
#     heap finish is an empty routine.
# usage: python3 -I facts.py PROGRAM [SCREEN FIRST_CALL MAIN FINISH]   (hex)
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sh4 import Image, lit_addr, branch_target

data = open(sys.argv[1], 'rb').read()
img = Image(data); B = img.base
H = img.h16; W = img.h32
yes = lambda c: 'yes' if c else 'NO'

seq = bytes.fromhex('e92008350364031fe0750b422074')
o = data.find(seq)
assert o >= 0 and not o & 1 and data.find(seq, o + 1) < 0
h = B + o; load = h - 2; call = h + 10
slot = lit_addr(load, H(load)); init = W(slot)

# 1. DIRECT32's six: ADD #31,R4; the copy cell into R3; MOV #-32,R6;
#    the begin cell into R7; AND R6,R4; the bytes cell into R2.
w = [H(init + 2 * i) for i in range(6)]
six = (w[0] == 0x741f and (w[1] & 0xff00) == 0xd300 and w[2] == 0xe6e0 and
       (w[3] & 0xff00) == 0xd700 and w[4] == 0x2469 and (w[5] & 0xff00) == 0xd200)
cells = [W(lit_addr(init + 2, w[1])), W(lit_addr(init + 6, w[3])), W(lit_addr(init + 10, w[5]))] if six else []
tail = next((pc for pc in range(init, init + 0x40, 2) if H(pc) >> 12 == 0xa), None)
print('initializer %08x (slot %08x): DIRECT32 six roles: %s' % (init, slot, yes(six)))
if six:
    print('  copy cell %08x, begin cell %08x, bytes cell %08x' % tuple(cells))
print('  first branch: %s' % (('bra %08x at %08x' % (branch_target(img, tail), tail)) if tail else 'none'))

# 2. The end word's literal and each of its loads in the start-up.
endlit = None
for pc in range(h - 0x30, h, 2):
    op = H(pc)
    if op >> 12 == 0xd:
        la = lit_addr(pc, op); v = W(la)
        if B <= v < 0x8c800000 and v != init: endlit = la
assert endlit
uses = []
for pc in range(h - 0x30, h, 2):
    op = H(pc)
    if op >> 12 == 0xd and lit_addr(pc, op) == endlit:
        rn = (op >> 8) & 15
        # the next instruction that reads @Rn into some register (mov.l @Rn,Rm: 6nm2 with m=rn)
        use = next((q for q in range(pc + 2, call, 2) if (H(q) & 0xf00f) == 0x6002 and ((H(q) >> 4) & 15) == rn), None)
        if use is None: uses.append((pc, None, None)); continue
        dst = (H(use) >> 8) & 15
        uses.append((pc, use, dst))
for pc, use, dst in uses:
    print('end-word literal %08x loaded at %08x: read through it at %s into r%s' % (
        endlit, pc, ('%08x' % use) if use else '-', dst if dst is not None else '-'))
# the top: r5 = (word & E0000000) | 0D000000; the begin: r0 = (word | 80000000) & ~31
dsts = sorted(d for _, _, d in uses if d is not None)
print('  one read gives the top (r5), one the begin (r0): %s' % yes(dsts == [0, 5]))

# 3. The stacked begin: mov.l r0,@(12,r15) (1f03) at h+6; any read of @(12,r15)
#    (mov.l @(12,r15),Rn: 5nf3) from there to the function's rts.
# the function's own return: RTS with MOV.L @R15+,R14 in its delay slot
rts = next(pc for pc in range(call, call + 0x200, 2) if H(pc) == 0x000b and H(pc + 2) == 0x6ef6)
reads = [pc for pc in range(h, rts, 2) if (H(pc) & 0xf0ff) == 0x50f3]
print('stacked begin at %08x: reads of @(12,r15) before the return at %08x: %s' % (
    h + 6, rts, ' '.join('%08x' % r for r in reads) or 'none'))
print('  not read again: %s' % yes(not reads))

# 4. Plasma Sword E's two starts.
if len(sys.argv) > 2:
    screen, first, main, finish = (int(x, 16) for x in sys.argv[2:6])
    # every branch between the screen's entry and the first call lands at or before it
    over = [pc for pc in range(screen, first, 2)
            if branch_target(img, pc) is not None and branch_target(img, pc) > first]
    print('50/60 Hz screen %08x: branches past the first start-up call at %08x: %s' % (
        screen, first, ' '.join('%08x' % x for x in over) or 'none'))
    print('  every path reaches the first start: %s' % yes(not over))
    # main: the first three calls in order with only loads, nops and jsrs between
    calls = []
    pc = main
    while len(calls) < 3 and pc < main + 0x40:
        op = H(pc)
        if branch_target(img, pc) is not None or op in (0x000b,): break
        if (op & 0xf0ff) == 0x400b:
            r = (op >> 8) & 15
            ld = next(q for q in range(pc - 2, main - 2, -2) if H(q) >> 12 == 0xd and (H(q) >> 8) & 15 == r)
            calls.append(W(lit_addr(ld, H(ld))))
        pc += 2
    print('main %08x calls, in order with no branch between: %s' % (main, ' '.join('%08x' % c for c in calls)))
    print('heap finish %08x is an empty routine (rts first): %s' % (finish, yes(H(finish) == 0x000b)))
