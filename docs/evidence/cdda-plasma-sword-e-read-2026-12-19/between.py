# SPDX-License-Identifier: GPL-3.0-only
# Plasma Sword (E), T7005D 50: what runs between the SDK's Maple finish and
# the second start-up, and whether any of it reaches the pad server, the DMA
# start routine (the reader's submit window) or Maple's registers.
# 1. The pd 1.09 driver's roles, from the submit window's pattern (as
#    docs/cdda-early-sdk-spec.md 3.3 finds them).
# 2. The pad init's four interrupt-chain handlers, and the driver exit that
#    removes them before it calls the finish (with the SR writes around).
# 3. Every function reached, within DEPTH calls, from the code that runs
#    after the finish returns and before the second start-up unmasks
#    interrupts; any that reach the roles of 1 or name A05F6Cxx; every
#    SR write on the way; every call through a register not named.
# 4. Every other chain registration in the program, and whether its handler
#    reaches the server or the DMA start routine.
# Prints addresses, counts and yes/no only.
# usage: python3 -I -B between.py PROGRAM DEPTH
import os, sys, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sh4 import Image, lit_addr, branch_target
from flow import walk, closure
data = open(sys.argv[1], 'rb').read(); img = Image(data); B = img.base
H = img.h16; W = img.h32; depth = int(sys.argv[2])
yes = lambda c: 'yes' if c else 'NO'
def find(pat):
    b = b''.join(struct.pack('<H', x) for x in pat); r = []; i = data.find(b)
    while i >= 0: r.append(B + i); i = data.find(b, i + 1)
    return r
win = find([0x904E, 0x63E2, 0x023E, 0x12D6, 0x904F, 0xE500])
srv = find([0x4C11, 0x8F46, 0xED00, 0xD232, 0x420B, 0x0009])
print('submit window S: %s; server consumer calls: %s' % (' '.join('%08x' % x for x in win), ' '.join('%08x' % x for x in srv)))
S = win[0]; call = srv[0] + 8
roles = {'DMA start routine (S-0x8A)': S - 0x8a, 'gate (S+0x8A)': S + 0x8a, 'ready (S+0xF4)': S + 0xf4,
         'consumer (S+0x10A)': S + 0x10a, 'driver entry (S-0x3D2)': S - 0x3d2, 'server entry (call-0x38)': call - 0x38}
for k, v in roles.items(): print('  %s: %08x' % (k, v))
print('  completion call %08x, its slot %08x holds %08x' % (call, lit_addr(srv[0] + 6, H(srv[0] + 6)), W(lit_addr(srv[0] + 6, H(srv[0] + 6)))))
DMA = S - 0x8a; SRV = call - 0x38; CONS = S + 0x10a
# Callers of the server entry and of the DMA start routine (BSR/BRA, and literal words).
def reach_sites(t):
    out = []
    for o in range(0, len(data) - 1, 2):
        pc = B + o; op = H(pc)
        if op >> 12 in (0xa, 0xb) and branch_target(img, pc) == t: out.append(pc)
        if op >> 12 == 0xd and W(lit_addr(pc, op)) == t: out.append(pc)
    return out
for name, t in (('server entry', SRV), ('DMA start routine', DMA), ('consumer', CONS)):
    s = reach_sites(t); print('%s %08x is named or reached at %d sites' % (name, t, len(s)))

# 2. The pad init: chain registrations (event in r4, handler in r5) and the driver exit.
ADD = None; DEL = None
def regs_before(site, n=32):
    r = {}
    first = site - 2 * n
    for p in range(site - 2, site - 2 * n, -2):
        if H(p) in (0x000b, 0x002b): first = p + 4; break
    for p in range(first, site + 4, 2):
        o = H(p)
        if p == site: continue
        if o >> 12 == 0xd: r[(o >> 8) & 15] = W(lit_addr(p, o))
        elif o >> 12 == 0x9: r[(o >> 8) & 15] = H(lit_addr(p, o))
        elif o >> 12 == 0xe: r[(o >> 8) & 15] = ((o & 0xff) ^ 0x80) - 0x80
        elif (o & 0xf00f) == 0x6003: r[(o >> 8) & 15] = r.get((o >> 4) & 15)
        elif o >> 12 in (0x5, 0x6, 0x7, 0x3, 0xc) or (o >> 12 == 0 and (o & 15) in (0xc, 0xd, 0xe, 0x2, 0xa)):
            r.pop((o >> 8) & 15, None)
    return r
INIT = 0x8c8b756c; EXIT = 0x8c8b78d8
calls, srw, _, _ = walk(img, INIT)
print('pad init %08x: SR writes at %s' % (INIT, ' '.join('%08x' % x for x in srw)))
handlers = []
for site, kind, t in calls:
    if kind == 'jsr' and t == W(lit_addr(INIT + 0x2a, H(INIT + 0x2a))):
        r = regs_before(site); handlers.append(r.get(5))
        print('  %08x: chain add %08x, event %04x, handler %08x' % (site, t, r.get(4, 0) & 0xffff, r.get(5, 0)))
        ADD = t
    elif t in (S - 0x3d2,):
        print('  %08x: the driver entry %08x' % (site, t))
print('the chain-add routine: %s' % ('%08x' % ADD if ADD else '?'))
calls, srw, lits, _ = walk(img, EXIT)
print('driver exit %08x: SR writes at %s' % (EXIT, ' '.join('%08x' % x for x in srw)))
for site, kind, t in calls:
    print('  %08x: %s %s' % (site, kind, '%08x' % t if t is not None else '(computed)'))
for p, v in lits:
    if v in (0xa05f6920, 0xa05f6900, 0x8c7aefb8): print('  literal %08x loaded at %08x' % (v, p))

# 3. The span after the finish, in three parts.
FIN = 0x8c8bf5ee
hot = {SRV: 'server entry', DMA: 'DMA start routine', CONS: 'consumer', S + 0x8a: 'gate', FIN: 'Maple finish',
       0x8c8b7484: 'frame handler', 0x8c8b7670: 'Maple error check', 0x8c8b74c6: 'DMA-end handler'}
SPANS = (
    ('A: the finish returns; the rest of the driver exit, the pad exit and the shut-down',
     [0x8c8b7918, 0x8c8b4f76, 0x8c86373c], {}),
    ('B: from the shut-down\'s return to the second start-up\'s pad init (main, the set-up, the start-up to 8c863642)',
     [0x8c8a0d20, 0x8c8635e0], {0x8c8a0d20: 0x8c8a0d28, 0x8c806e20: 0x8c806e4c, 0x8c8635e0: 0x8c86363c}),
    ('C: the pad init and the start-up to its unmask at 8c86364c',
     [0x8c86363c], {0x8c86363c: 0x8c86364c}))
for title, roots, stops in SPANS:
    print('span %s' % title)
    print('  roots: %s; stops: %s' % (' '.join('%08x' % r for r in roots), ' '.join('%08x@%08x' % kv for kv in stops.items()) or '-'))
    fs, comp, walked = closure(img, roots, depth, stops)
    print('  functions reached within %d calls: %d; instructions walked: %d' % (depth, len(fs), len(walked)))
    for f, v in hot.items(): print('    reaches %s %08x: %s' % (v, f, yes(f in fs or f in walked)))
    maple = []; sr_all = []
    for f in sorted(fs):
        c, srw, lits, _ = walk(img, f, stops.get(f))
        sr_all += [(f, p) for p in srw]
        for p, v in lits:
            if v is not None and ((v & 0xffffff00) in (0xa05f6c00, 0xa05f6900) or v == 0x8c7cc9cc): maple.append((f, p, v))
    pool = [(f, p, v) for f in sorted(fs) for p, v in walk(img, f, stops.get(f))[2]
            if v is not None and 0x0c923f58 <= (v & 0x1fffffff) < 0x0d000000]
    print('  literals naming RAM from the program\'s end (8c923f58) to 8d000000, the pool and the lease: %d' % len(pool))
    for f, p, v in pool: print('    %08x in %08x: %08x' % (p, f, v))
    print('  Maple, Holly-interrupt or manager-cell literals loaded: %d' % len(maple))
    for f, p, v in maple: print('    %08x in %08x: %08x' % (p, f, v))
    print('  SR writes: %d (first: the IMASK each sets; an OR #240 sets 15)' % len(sr_all))
    for f, p in sr_all:
        o = [H(q) for q in range(p - 8, p, 2)]
        print('    %08x in %08x (preceded by %s)' % (p, f, ' '.join('%04x' % x for x in o)))
    print('  calls through a register not named: %d' % len(comp))
    for f, site, kind in comp: print('    %08x in %08x (%s)' % (site, f, kind))

# 4. Every chain registration in the program (calls of the chain-add routine), and its handler.
if ADD:
    sites = []
    for o in range(0, len(data) - 1, 2):
        pc = B + o; op = H(pc)
        if (op & 0xf0ff) == 0x400b:
            r = regs_before(pc)
            if r.get((op >> 8) & 15) == ADD: sites.append((pc, r))
    print('chain registrations in the program: %d' % len(sites))
    for pc, r in sites:
        h = r.get(5)
        if not isinstance(h, int) or not img.inside(h, 2):
            print('  %08x: handler not a literal' % pc); continue
        hs, _, hw = closure(img, [h], depth)
        print('  %08x: event %04x handler %08x; reaches the server: %s; the DMA start: %s' %
              (pc, r.get(4, 0) & 0xffff, h, yes(SRV in hs or SRV in hw), yes(DMA in hs or DMA in hw)))

# 5. The pad API routines that call the server: their entries, and every
# word that names one (a literal a JSR loads, or a data word a computed call
# could read). Whether any such load lies in spans A to C.
named = {}
for o in range(0, len(data) - 3, 4):
    v = struct.unpack_from('<I', data, o)[0]
    named.setdefault(v, []).append(B + o)
loads = {}
for o in range(0, len(data) - 1, 2):
    pc = B + o; op = H(pc)
    if op >> 12 == 0xd: loads.setdefault(lit_addr(pc, op), []).append(pc)
def entry_of(a):
    for c in range(a, a - 0x400, -2):
        if (c in named or any(branch_target(img, p) == c for p in range(c - 0x200, c + 0x200, 2) if H(p) is not None and H(p) >> 12 in (0xa, 0xb))) and a in walk(img, c)[3]:
            return c
    return None
sites = [s for s in reach_sites(SRV) if H(s) >> 12 in (0xa, 0xb)]
api = sorted({entry_of(s) for s in sites} - {None})
print('server call sites: %d; their routines: %d' % (len(sites), len(api)))
span_walk = set()
for title, roots, stops in SPANS: span_walk |= closure(img, roots, depth, stops)[2]
for f in api:
    ws = named.get(f, []) + named.get(f | 0xa0000000, [])
    ld = [p for w in ws for p in loads.get(w, [])]
    data_words = [w for w in ws if w not in loads]
    print('  %08x: words naming it %d (loaded at %s); words no load names %d; a load in spans A-C: %s' %
          (f, len(ws), ' '.join('%08x' % p for p in ld[:6]) or '-', len(data_words), yes(any(p in span_walk for p in ld))))
