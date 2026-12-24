# SPDX-License-Identifier: GPL-3.0-only
# Plasma Sword (E): the shut-down its main runs between its two starts, and
# the SDK Maple finish it reaches, set against the finish the reader's
# controller-shutdown proof binds (src/loader/vmu_native_controller_shutdown.inc,
# controller_shutdown_source). Also the byte flag that gates the finish, and
# the start-up's call that sets it. Prints addresses, counts, yes/no and a
# few literal values only.
# usage: python3 -I -B finish.py PROGRAM SHUTDOWN STARTUP   (hex)
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sh4 import Image, lit_addr, branch_target

# The proof's 82 halfwords. Loads (0xD000 and 0x9000 forms) are compared by
# their top byte only, as the proof compares them.
BODY = (0x2fe6,0x2fd6,0x2fc6,0x2fb6,0x2fa6,0x2f96,0x4f22,0xdd00,
        0x4d0b,0x0009,0xdb00,0x6903,0xde00,0xda00,0xa007,0xec01,
        0x4d0b,0x0009,0x6503,0x4b0b,0x6493,0x30a7,0x8905,0x9000,
        0x62e2,0x032e,0x5136,0x21c8,0x8bf2,
        0x9000,0xe400,0x62e2,0x032e,0x1346,0x63e2,0x023e,0x1245,
        0x63e2,0x023e,0x1244,0x63e2,0xd100,0x023e,0x9000,0x0216,
        0x9000,0x63e2,0xd100,0x023e,0x9000,0x0216,0x9000,0x63e2,
        0xd100,0x023e,0x4d0b,0x1211,
        0x9a00,0xa007,0x6903,0x4d0b,0x0009,0x6503,0x4b0b,0x6493,
        0x30a7,0x8905,0x9000,0x62e2,0x032e,0x5136,0x21c8,0x8bf2,
        0x4f26,0xe000,0x69f6,0x6af6,0x6bf6,0x6cf6,0x6df6,0x000b,0x6ef6)
LONGS = ((14, 'timer helper'), (20, 'delta helper'), (24, 'manager cell'), (26, 'first limit, the proof wants 000186a0'),
         (82, 'the proof wants 6155404f'), (94, 'the proof wants c3500000'), (106, 'the proof wants 0cff0000'))
WORDS = ((46, 0x10f4), (58, 0x10f4), (86, 0x008c), (90, 0x10f4), (98, 0x0080), (102, 0x10f4), (114, 0x4268), (134, 0x10f4))

data = open(sys.argv[1], 'rb').read()
img = Image(data); B = img.base; E = B + len(data)
H = img.h16; W = img.h32
shut = int(sys.argv[2], 16); start = int(sys.argv[3], 16)
yes = lambda c: 'yes' if c else 'NO'

def calls(f, limit=600):
    """(site, target) of each JSR through a register last set by a literal
    load, and each BSR, up to the first RTS."""
    regs, out = {}, []
    for pc in range(f, min(E - 1, f + 2 * limit), 2):
        op = H(pc); n = (op >> 8) & 15
        if op >> 12 == 0xd: regs[n] = W(lit_addr(pc, op))
        elif (op & 0xf0ff) in (0x400b, 0x402b):
            if regs.get(n): out.append((pc, regs[n]))
            if (op & 0xf0ff) == 0x402b: break
        elif op >> 12 == 0xb: out.append((pc, branch_target(img, pc)))
        elif op >> 12 in (0x3, 0x6, 0x7, 0x9, 0xe) or (op & 0xf00f) in (0x2009, 0x200a, 0x200b): regs.pop(n, None)
        if op == 0x000b: break
    return out

def same(x, v):
    return v is not None and ((v & 0xff00) if (x & 0xf000) in (0xd000, 0x9000) else v) == x

def lead(f):
    n = 0
    while n < len(BODY) and same(BODY[n], H(f + 2 * n)): n += 1
    return n

# The finish: the first routine within three calls of the shut-down that
# matches at least the proof's first 58 halfwords.
found, todo, seen = None, [(shut, [shut])], set()
while todo and not found:
    f, path = todo.pop(0)
    if f in seen or not (B <= f < E): continue
    seen.add(f)
    if lead(f) >= 58: found = (f, path); break
    if len(path) <= 3: todo += [(t, path + [t]) for _, t in calls(f)]
if not found:
    print('no routine within three calls of %08x matches the proof\'s first 58 halfwords' % shut); sys.exit(0)
f, path = found
n = lead(f)
print('shut-down %08x reaches the Maple finish %08x: %s' % (shut, f, ' > '.join('%08x' % x for x in path)))
print('  the proof\'s first %d of %d halfwords match (loads by their top byte)' % (n, len(BODY)))
shift = 0
if n < len(BODY):
    op = H(f + 2 * n)
    print('  at +%d the proof wants %04x; the program has %04x' % (2 * n, BODY[n], op))
    if op >> 12 == 0xa and BODY[n] >> 12 == 0xa:
        t = branch_target(img, f + 2 * n) - f; want = 2 * n + 4 + 2 * (BODY[n] & 0xfff)
        shift = t - want
        print('  both are branches to the second wait\'s head: the proof\'s to +%d, the program\'s to +%d' % (want, t))
        # The delay slot, then the rest of the body moved by the same amount.
        rest = all(same(BODY[i], H(f + 2 * i + (shift if i > n + 1 else 0))) for i in range(n + 1, len(BODY)))
        print('  the delay slot in place and the other %d halfwords %d bytes later match: %s' % (len(BODY) - n - 1, shift, yes(rest)))
for off, what in LONGS:
    print('  long at +%d: %08x (%s)' % (off, W(lit_addr(f + off, H(f + off))), what))
for off, want in WORDS:
    at = f + off + (shift if off > 2 * n else 0)
    print('  word at +%d: %04x (the proof wants %04x)' % (at - f, H(lit_addr(at, H(at))), want))

# The gate: the call on the path into the finish's caller, skipped when a byte flag is 0.
flag = None
for parent, child in zip(path, path[1:]):
    for site, t in calls(parent):
        if t != child: continue
        for q in range(site - 16, site, 2):
            a, b, c = H(q), H(q + 2), H(q + 4)
            if a is None or b is None or c is None: continue
            if (a & 0xf00f) == 0x6000 and (b & 0xf00f) == 0x2008 and ((b >> 8) & 15) == ((b >> 4) & 15) == ((a >> 8) & 15) \
               and c >> 8 == 0x89 and branch_target(img, q + 4) > site:
                src = (a >> 4) & 15
                for p in range(q - 2, q - 24, -2):
                    o = H(p)
                    if o >> 12 == 0xd and (o >> 8) & 15 == src: flag = W(lit_addr(p, o)); break
                if flag: print('the call of %08x at %08x is skipped when the byte at %08x is 0' % (child, site, flag))
if not flag:
    print('no byte-flag gate found on the path'); sys.exit(0)

# The setter: a start-up callee that stores 1 to the flag after testing its
# stacked R6 (@r15) and R5 (@(4,r15)), and the constants the start-up passes it.
for site, t in calls(start):
    body = [(t + 2 * i, H(t + 2 * i)) for i in range(80)]
    hit = None
    for i in range(len(body) - 3):
        (p0, a), (_, b), (_, c) = body[i], body[i + 1], body[i + 2]
        if a >> 12 == 0xd and W(lit_addr(p0, a)) == flag and (b & 0xf0ff) == 0xe001 and \
           (c & 0xf00f) == 0x2000 and ((c >> 8) & 15) == ((a >> 8) & 15) and ((c >> 4) & 15) == ((b >> 8) & 15):
            hit = p0; break
    if not hit: continue
    saves = any(o == 0x1f51 for _, o in body[:24]) and any(o == 0x2f62 for _, o in body[:24])
    # Each read-back (MOV.L @R15,Rn or MOV.L @(4,R15),Rn) is followed by
    # TST Rn,Rn and a BT past the store.
    tests = [p for p, o in body if p < hit and ((o & 0xf0ff) == 0x60f2 or (o & 0xf0ff) == 0x50f1)
             and H(p + 2) == (0x2008 | ((o >> 8) & 15) << 8 | ((o >> 8) & 15) << 4)
             and H(p + 4) >> 8 == 0x89 and branch_target(img, p + 4) > hit]
    print('the start-up\'s callee %08x (called at %08x) stores 1 to %08x at %08x' % (t, site, flag, hit))
    print('  it keeps R5 at @(4,r15) and R6 at @r15, and reads both back before the store: %s' % yes(saves and len(tests) == 2))
    args = {}
    for p in range(site - 8, site + 4, 2):
        o = H(p); r = (o >> 8) & 15
        if o >> 12 == 0xd: args[r] = '%08x' % W(lit_addr(p, o))
        elif o >> 12 == 0xe: args[r] = '%d' % (((o & 0xff) ^ 0x80) - 0x80)
    print('  the start-up passes r4 = %s, r5 = %s, r6 = %s' % (args.get(4, '?'), args.get(5, '?'), args.get(6, '?')))
