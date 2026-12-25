#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""How far into its 3D work area Yamazaki's program can reach.

usage: B2_CORPUS=<bundle> python3 work_area.py [-v] [--any-slot] [--maybe]

--maybe (added by the second reader): where two paths meet and only one holds a base value, the plain walk
drops it and says nothing. With --maybe the value is kept, with its range. It also prints the saved registers
that hold a base value at a call, against those the called routines read before they write them.

Follows every value derived from the work area's base (the word at 8C2B4E8C) through the library's routines,
from each routine's entry, over every branch, with an interval for each register and stack slot. Prints, for
each instruction that uses such a value as an address, the lowest and highest offset it can have. Prints
addresses and offsets only; the program is read in place.

What it does not do: it does not follow a pointer that a routine keeps in memory other than its own stack (each
such store is listed), and a pointer that walks in a loop gets no upper bound here (each is listed as a walk).
"""
import os, sys, struct
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'cdda-b2-study-2026-12-05'))
import corpus
c = corpus.load()
b = open([c[i]['path'] for i in c if i.split('-')[0] == '473'][0], 'rb').read()
B = 0x8C010000; E = B + len(b)
BASEWORD = int(os.environ.get('WORD', '8C2B4E8C'), 16)
LO, HI = 0x8C074000, 0x8C0D3000
INF = 1 << 40
half = lambda a: struct.unpack_from('<H', b, a - B)[0]
word = lambda a: struct.unpack_from('<I', b, a - B)[0]
s8 = lambda v: v - 256 if v & 128 else v
s12 = lambda v: v - 4096 if v & 2048 else v
s16 = lambda v: v - 65536 if v & 32768 else v
TOP = None
I = lambda lo, hi=None: ('i', lo, lo if hi is None else hi)

def norm(v):
    if v is None: return None
    k, lo, hi = v
    if k == 'i' and (lo < -(1 << 31) or hi >= 1 << 32): return None
    return (k, max(lo, -INF), min(hi, INF))
def add(x, y, sign=1):
    if x is None and y is None: return None
    for p, q in ((x, y), (y, x)) if sign == 1 else ((x, y),):
        if p is not None and p[0] in 'bs':
            if q is None: return (p[0], -INF, INF) if p[0] == 'b' else None
            if q[0] == 'i':
                return norm((p[0], p[1] + q[1], p[2] + q[2]) if sign == 1 else (p[0], p[1] - q[2], p[2] - q[1]))
            return None
    if x is None or y is None or y[0] != 'i' or x[0] != 'i': return None
    return norm(('i', x[1] + y[1], x[2] + y[2]) if sign == 1 else ('i', x[1] - y[2], x[2] - y[1]))
def scale(x, n):
    return norm(('i', x[1] << n, x[2] << n)) if x is not None and x[0] == 'i' else None
def shr(x, n):
    return ('i', x[1] >> n, x[2] >> n) if x is not None and x[0] == 'i' and x[1] >= 0 else ('i', 0, 0xffffffff >> n)
def join(x, y, wide):
    if x == y: return x
    if x is None or y is None:
        z = x or y
        return z if z[0] == 'b' and KEEP else None
    if x[0] != y[0]:
        z = x if x[0] == 'b' else y if y[0] == 'b' else None
        return z if z and KEEP else None
    lo, hi = min(x[1], y[1]), max(x[2], y[2])
    if wide:
        if lo < x[1]: lo = -INF
        if hi > x[2]: hi = INF
    if x[0] == 'i' and (abs(lo) >= INF or hi >= INF): return None
    return (x[0], lo, hi)
KEEP = '--maybe' in sys.argv
held = {}  # call -> (target, saved registers that hold a base value)
ANYSLOT = '--any-slot' in sys.argv
access, kept, passed, notes = {}, {}, {}, set()

class St:
    def __init__(s): s.r = [None] * 16; s.r[15] = ('s', 0, 0); s.m = {}; s.pr = None
    def copy(s):
        n = St(); n.r = list(s.r); n.m = dict(s.m); return n
def hit(pc, v, size, kind):
    if v is not None and v[0] == 'b':
        o = access.get((pc, kind)); lo, hi = v[1], v[2] + size
        access[(pc, kind)] = (min(lo, o[0]), max(hi, o[1])) if o else (lo, hi)
def rd(st, a, size, pc):
    hit(pc, a, size, 'read')
    if a is not None and a[0] == 's' and a[1] == a[2] and size == 4: return st.m.get(a[1])
    if a is not None and a[0] == 'i' and a[1] == a[2]:
        x = a[1]
        if x & 0x1fffffff == BASEWORD & 0x1fffffff and size == 4: return ('b', 0, 0)
        if x in FAKE: return FAKE[x]
    if ANYSLOT and size == 4 and (a is None or a[0] == 's'):
        # a read at an address not known here: it may be any base pointer the routine keeps on its stack
        v = [w for w in st.m.values() if w is not None and w[0] == 'b']
        if v: return ('b', min(w[1] for w in v), max(w[2] for w in v))
    return None if size == 4 else I(-32768, 32767) if size == 2 else I(-128, 127)
def wr(st, a, size, v, pc):
    hit(pc, a, size, 'write')
    if a is not None and a[0] == 's' and a[1] == a[2]:
        if size == 4: st.m[a[1]] = v
        else: st.m.pop(a[1] & ~3, None)
    elif v is not None and v[0] == 'b': kept[pc] = (a, v)

def step(st, pc):
    """one instruction, no control flow"""
    o = half(pc); r = st.r; n = o >> 8 & 15; m = o >> 4 & 15; t = o >> 12; d = o & 15
    if t == 0xD:
        a = (pc & ~3) + 4 + 4 * (o & 255); r[n] = I(word(a)); return
    if t == 9: r[n] = I(s16(half(pc + 4 + 2 * (o & 255)))); return
    if t == 0xE: r[n] = I(s8(o & 255)); return
    if t == 7: r[n] = add(r[n], I(s8(o & 255))); return
    if t == 6:
        if d < 3: r[n] = rd(st, r[m], 1 << d, pc); return
        if d == 3: r[n] = r[m]; return
        if d in (4, 5, 6):
            sz = 1 << (d - 4); v = rd(st, r[m], sz, pc); r[m] = add(r[m], I(sz)); r[n] = v; return
        x = r[m]
        if d == 12: r[n] = x if x and x[0] == 'i' and 0 <= x[1] and x[2] < 256 else I(0, 255); return
        if d == 13: r[n] = x if x and x[0] == 'i' and 0 <= x[1] and x[2] < 65536 else I(0, 65535); return
        if d == 14: r[n] = x if x and x[0] == 'i' and -128 <= x[1] and x[2] < 128 else I(-128, 127); return
        if d == 15: r[n] = x if x and x[0] == 'i' and -32768 <= x[1] and x[2] < 32768 else I(-32768, 32767); return
        if d == 11: r[n] = I(-x[2], -x[1]) if x and x[0] == 'i' else None; return
        if x is not None and x[0] == 'b': notes.add('%08X other arithmetic on the base' % pc)
        r[n] = None; return
    if t == 2:
        if d < 3: wr(st, r[n], 1 << d, r[m], pc); return
        if d in (4, 5, 6):
            sz = 1 << (d - 4); v = r[m]; r[n] = add(r[n], I(-sz)); wr(st, r[n], sz, v, pc); return
        if d == 9:
            for x in (r[m], r[n]):
                if x and x[0] == 'i' and x[1] == x[2] and x[1] >= 0: r[n] = I(0, x[1]); return
            r[n] = None; return
        if d == 10 and n == m: r[n] = I(0); return
        if d in (10, 11, 13):
            if any(x is not None and x[0] == 'b' for x in (r[n], r[m])): notes.add('%08X other arithmetic on the base' % pc)
            r[n] = None
        return
    if t == 3:
        if d == 12: r[n] = add(r[n], r[m])
        elif d == 8:
            if r[n] and r[m] and r[n][0] == 'b' and r[m][0] == 'b': r[n] = None
            else: r[n] = add(r[n], r[m], -1)
        elif d in (4, 10, 11, 14, 15): r[n] = None
        return
    if t == 4:
        k = o & 255
        q = {0x00: 1, 0x08: 2, 0x18: 8, 0x28: 16, 0x20: 1}
        if k in q: r[n] = scale(r[n], q[k]); return
        if k in (0x01, 0x09, 0x19, 0x29): r[n] = shr(r[n], {1: 1, 9: 2, 0x19: 8, 0x29: 16}[k]); return
        if k == 0x10: r[n] = add(r[n], I(-1)); return
        if k & 15 in (12, 13):
            x = r[m]
            if x and x[0] == 'i' and x[1] == x[2]: r[n] = scale(r[n], x[1]) if x[1] >= 0 else shr(r[n], -x[1])
            else: r[n] = None
            return
        if k & 15 in (2, 3) : r[n] = add(r[n], I(-4)); wr(st, r[n], 4, None, pc); return
        if k & 15 in (6, 7): rd(st, r[n], 4, pc); r[n] = add(r[n], I(4)); return
        if k & 15 == 15:
            r[n] = add(r[n], I(2)) if n != m else r[n]; r[m] = add(r[m], I(2)); return
        if k in (0x21, 0x04, 0x05, 0x24, 0x25): r[n] = None
        return
    if t == 0:
        if d in (4, 5, 6): wr(st, add(r[0], r[n]), 1 << (d - 4), r[m], pc); return
        if d in (12, 13, 14): r[n] = rd(st, add(r[0], r[m]), 1 << (d - 12), pc); return
        if d in (2, 10) or o & 255 == 0x29: r[n] = None; return
        if o & 255 in (0x83, 0x93, 0xA3, 0xB3): hit(pc, r[n], 32, 'cache line'); return
        if o & 255 == 0xC3: hit(pc, r[n], 32, 'write'); return
        if d == 15: r[n] = add(r[n], I(4)); r[m] = add(r[m], I(4)); return
        return
    if t == 1: wr(st, add(r[n], I(4 * d)), 4, r[m], pc); return
    if t == 5: r[n] = rd(st, add(r[m], I(4 * d)), 4, pc); return
    if t == 8:
        k = o >> 8 & 15
        if k == 0: wr(st, add(r[m], I(d)), 1, r[0], pc)
        elif k == 1: wr(st, add(r[m], I(2 * d)), 2, r[0], pc)
        elif k == 4: r[0] = rd(st, add(r[m], I(d)), 1, pc)
        elif k == 5: r[0] = rd(st, add(r[m], I(2 * d)), 2, pc)
        return
    if t == 0xC:
        k = o >> 8 & 15; im = o & 255
        if k == 7: r[0] = I((pc & ~3) + 4 + 4 * im)
        elif k == 9: r[0] = I(0, im)
        elif k in (10, 11): r[0] = I(0, r[0][2] | im) if r[0] and r[0][0] == 'i' and r[0][1] >= 0 and r[0][2] < 256 else None
        elif k in (4, 5, 6): r[0] = None
        return
    if t == 0xF:
        if d == 6: hit(pc, add(r[0], r[m]), 8, 'read')
        elif d == 7: hit(pc, add(r[0], r[n]), 8, 'write')
        elif d == 8: hit(pc, r[m], 8, 'read')
        elif d == 9: hit(pc, r[m], FS.get(pc, 8), 'read'); r[m] = add(r[m], I(FS.get(pc, 4)))
        elif d == 10: hit(pc, r[n], 8, 'write')
        elif d == 11: r[n] = add(r[n], I(-FS.get(pc, 4))); hit(pc, r[n], 8, 'write')
FAKE = {}  # address -> value, for the routines that take the destination from the library's own record
FS = {}   # pc -> 4 or 8, filled by sizes()

def sizes(entry):
    """fmov size at each instruction: the fschg state, single at entry"""
    FS.clear(); todo = [(entry, 4)]; seen = set()
    while todo:
        pc, z = todo.pop()
        while (pc, z) not in seen and LO <= pc < HI:
            seen.add((pc, z)); o = half(pc)
            if FS.get(pc, z) != z: notes.add('%08X fmov size not settled' % pc)
            FS[pc] = z
            if o == 0xF3FD: z = 12 - z
            nxt = [t for t, _, _ in flow(pc, None)]
            if not nxt: break
            if not delayed(o):
                for q in nxt[1:]: todo.append((q, z))
            else:
                FS[pc + 2] = z
                if half(pc + 2) == 0xF3FD: z = 12 - z
                for q in nxt[1:]: todo.append((q, z))
            pc = nxt[0]
JUMP = {}  # pc of jmp/jsr/braf -> target, found by the walk
def delayed(o):
    return o >> 12 in (10, 11) or o >> 8 in (0x8D, 0x8F) or o in (0x000B, 0x002B) or o & 0xF0FF in (0x400B, 0x402B, 0x0023, 0x0003)
def flow(pc, st):
    """successors: (address, kind, call target)"""
    o = half(pc)
    if o >> 12 == 0xA: return [(pc + 4 + 2 * s12(o & 4095), 'bra', None)]
    if o >> 12 == 0xB: return [(pc + 4, 'call', pc + 4 + 2 * s12(o & 4095))]
    if o >> 8 in (0x89, 0x8B): return [(pc + 2, 'fall', None), (pc + 4 + 2 * s8(o & 255), 'b', None)]
    if o >> 8 in (0x8D, 0x8F): return [(pc + 4, 'fall', None), (pc + 4 + 2 * s8(o & 255), 'b', None)]
    if o in (0x000B, 0x002B): return []
    if o & 0xF0FF == 0x400B: return [(pc + 4, 'call', JUMP.get(pc))]
    if o & 0xF0FF == 0x402B: return [(JUMP[pc], 'bra', None)] if pc in JUMP else []
    if o & 0xF0FF in (0x0023, 0x0003): 
        # A walk that does not keep the registers (st is None) says nothing here.
        if st is not None:
            holds = any(v is not None and v[0] == 'b' for v in st.r + list(st.m.values()))
            notes.add('%08X braf/bsrf not followed%s' % (pc, ': A BASE VALUE IS HELD' if holds else ', no base value held'))
        return []
    return [(pc + 2, 'fall', None)]

def analyse(entry, init):
    st0 = St()
    for k, v in init.items(): st0.r[k] = v
    state = {entry: st0}; count = {}; todo = [entry]
    while todo:
        pc = todo.pop(); st = state[pc].copy()
        if not (LO <= pc < HI): notes.add('%08X leaves the library range' % pc); continue
        o = half(pc)
        if o & 0xF0FF in (0x400B, 0x402B):
            v = st.r[o >> 8 & 15]
            if v and v[0] == 'i' and v[1] == v[2]: JUMP[pc] = v[1]
            elif pc not in JUMP: notes.add('%08X jump target not a constant' % pc)
        if delayed(o): step(st, pc + 2)
        elif not (o >> 8 in (0x89, 0x8B)): step(st, pc)
        for q, kind, target in flow(pc, st):
            n = st.copy()
            if kind == 'call':
                args = {k: n.r[k] for k in range(4, 8) if n.r[k] is not None and n.r[k][0] == 'b'}
                others = {k: n.r[k] for k in list(range(0, 4)) + list(range(8, 15)) if n.r[k] is not None and n.r[k][0] == 'b'}
                if others: held.setdefault((pc, target), set()).update(k for k in others if k >= 8)
                if args: passed.setdefault((pc, target), {}).update(args)
                for k in range(8): n.r[k] = None
            if q not in state: state[q] = n; todo.append(q); continue
            count[q] = count.get(q, 0) + 1; w = count[q] > 24
            old = state[q]; new = St()
            new.r = [join(x, y, w) for x, y in zip(old.r, n.r)]
            new.m = {k: join(old.m[k], n.m[k], w) for k in old.m if k in n.m}
            if new.r != old.r or new.m != old.m: state[q] = new; todo.append(q)
    return state

def reg_use(o):
    """(read, written) general registers of one instruction; a push of a saved register is not a read"""
    n = o >> 8 & 15; m = o >> 4 & 15; t = o >> 12; d = o & 15
    if t in (0xD, 9, 0xE): return set(), {n}
    if t == 7: return {n}, {n}
    if t == 6: return {m}, {n} | ({m} if d in (4, 5, 6) else set())
    if t == 2: return ({n} if d == 6 and n == 15 else {n, m}), ({n} if d in (4, 5, 6, 9, 10, 11, 13) else set())
    if t == 3: return {n, m}, ({n} if d in (4, 8, 10, 11, 12, 14, 15) else set())
    if t == 4:
        lds = d in (10, 11, 14) or o & 255 in (0x11, 0x15)
        return ({n, m} if d in (12, 13, 15) else {n}), (set() if lds else {n})
    if t == 0:
        if d in (4, 5, 6): return {0, n, m}, set()
        if d in (12, 13, 14): return {0, m}, {n}
        if d in (2, 10) or o & 255 == 0x29: return set(), {n}
        return ({n} if d == 3 else {n, m} if d == 15 else set()), set()
    if t == 1: return {n, m}, set()
    if t == 5: return {m}, {n}
    if t == 8: return ({0, m} if n in (0, 1) else {m} if n in (4, 5) else {0} if n == 8 else set()), ({0} if n in (4, 5) else set())
    if t == 0xF and 6 <= d <= 11:
        return ({0, m} if d == 6 else {0, n} if d == 7 else {m} if d in (8, 9) else {n}), ({m} if d == 9 else {n} if d == 11 else set())
    return (set(), {0}) if t == 0xC and n in (4, 5, 6, 7) else ({0}, set()) if t == 0xC else (set(), set())
def reads_first(entry):
    """the registers r8 to r14 that a routine can read before it writes them"""
    st = {}; todo = [(entry, frozenset())]; bad = set()
    while todo:
        pc, w = todo.pop()
        if pc in st:
            if st[pc] <= w: continue
            w &= st[pc]
        st[pc] = w; o = half(pc); w = set(w)
        for p in [pc] + ([pc + 2] if delayed(o) else []):
            rd_, wr_ = reg_use(half(p)); bad |= {x for x in rd_ if 8 <= x <= 14 and x not in w}; w |= wr_
        if o & 0xF0FF in (0x400B, 0x402B):
            for k in range(pc - 2, pc - 24, -2):
                q = half(k)
                if q >> 12 == 0xD and q >> 8 & 15 == o >> 8 & 15: JUMP[pc] = word((k & ~3) + 4 + 4 * (q & 255)); break
        todo += [(q, frozenset(w)) for q, _, _ in flow(pc, None) if LO <= q < HI]
    return bad

LOOPSTOP = set()
def analyse_loop(head, init):
    """one pass from the loop's head: the pointer registers where it comes back to the head"""
    out = {}; st0 = St()
    for k, v in init.items(): st0.r[k] = v
    todo = [(head, st0, 0)]
    while todo:
        pc, st, n = todo.pop()
        if n > 400: notes.add('%08X pass too long' % head); continue
        st = st.copy(); o = half(pc)
        if delayed(o): step(st, pc + 2)
        elif not (o >> 8 in (0x89, 0x8B)): step(st, pc)
        for q, kind, target in flow(pc, st):
            m = st.copy()
            if q == head:
                for k in init:
                    v = m.r[k]
                    if v is None or v[0] != 'b': notes.add('r%d lost in the pass' % k); continue
                    out[k] = join(out[k], v, False) if k in out else v
            elif q >= head and q <= max_back(head): todo.append((q, m, n + 1))
    return out
def max_back(head):
    return max(p for p in range(head, head + 400, 2) if half(p) >> 8 in (0x89, 0x8B, 0x8D, 0x8F) and p + 4 + 2 * s8(half(p) & 255) == head)

def entries():
    """bsr targets, and words that point into the range and are not only jump targets"""
    e = {}
    for a in range(LO, HI, 2):
        o = half(a)
        if o >> 12 == 0xB:
            t = a + 4 + 2 * s12(o & 4095)
            if LO <= t < HI: e.setdefault(t, set()).add('bsr')
    return e
def func_entry(a):
    """the routine's first instruction: just after the previous routine's rts and its literals"""
    return a
if __name__ == '__main__':
    loads = [a for a in range(LO, HI, 2) if half(a) >> 12 == 0xD and (a & ~3) + 4 + 4 * (half(a) & 255) + 4 <= E
             and word((a & ~3) + 4 + 4 * (half(a) & 255)) == BASEWORD]
    # candidate entries: every word anywhere in the program that points into the range, and every bsr target
    cand = set(entries())
    for i in range(0, len(b) - 3, 4):
        w = struct.unpack_from('<I', b, i)[0]
        if LO <= w < HI and not w & 1: cand.add(w)
    jumponly = set()
    for a in range(LO, HI, 2):       # literals used only by a jmp are inside a routine
        o = half(a)
        if o & 0xF0FF == 0x402B:
            n = o >> 8 & 15
            for k in range(a - 2, a - 24, -2):
                q = half(k)
                if q >> 12 == 0xD and q >> 8 & 15 == n: jumponly.add(word((k & ~3) + 4 + 4 * (q & 255))); break
    # prologue test: a true entry saves registers or is a leaf; jump-only targets are taken only when nothing else reaches the load
    seen_loads = {}
    order = sorted(cand - jumponly) + sorted(cand & jumponly)
    total = set()
    for e in order:
        # cheap reachability first
        todo = [e]; vis = set()
        try:
            while todo:
                p = todo.pop()
                while LO <= p < HI and p not in vis:
                    vis.add(p); o = half(p)
                    if o & 0xF0FF in (0x400B, 0x402B):
                        for k in range(p - 2, p - 24, -2):
                            q = half(k)
                            if q >> 12 == 0xD and q >> 8 & 15 == o >> 8 & 15: JUMP[p] = word((k & ~3) + 4 + 4 * (q & 255)); break
                    f = [t for t, _, _ in flow(p, None)]
                    if not f: break
                    todo += f[1:]; p = f[0]
        except struct.error: continue
        got = [l for l in loads if l in vis or any(l == v + 2 and delayed(half(v)) for v in (l - 2,) if v in vis)]
        if not got: continue
        if e in jumponly and all(g in seen_loads for g in got): continue
        sizes(e); analyse(e, {})
        for g in got: seen_loads.setdefault(g, []).append(e)
        total.add(e)
    # values handed to a callee
    done = set(); work = True
    while work:
        work = False
        for (pc, t), args in sorted(passed.items(), key=str):
            key = (t, tuple(sorted(args.items())))
            if t is None or key in done: continue
            done.add(key); work = True
            if LO <= t < HI: sizes(t); analyse(t, dict(args))
            else: notes.add('%08X hands a base value to %08X, outside the range' % (pc, t))
            break
    main_access = dict(access)
    print('loads of the base word %08X in the range: %d; reached from a routine entry: %d' % (BASEWORD, len(loads), len(seen_loads)))
    for l in loads:
        if l not in seen_loads: print('  not reached: %08X' % l)
    print('routine entries that reach one: %d' % len(total))
    if '-v' in sys.argv: print('  ' + ' '.join('%08X' % e for e in sorted(total)))
    f = lambda v: '-inf' if v <= -INF else 'unbounded' if v >= INF // 2 else '%X' % v if v >= 0 else '-%X' % -v
    def table():
      tab = {}
      for (pc, kind), (lo, hi) in access.items(): tab.setdefault((kind, f(lo), f(hi)), []).append(pc)
      print('\nuses of a value derived from the base as an address: %d' % len(access))
      for (kind, lo, hi), p in sorted(tab.items(), key=lambda x: (x[0][0], -len(x[1]))):
        print('  %-10s offsets %s..%s: %d instructions%s' % (kind, lo, hi, len(p),
              ' ' + ' '.join('%08X' % q for q in sorted(p)) if hi == 'unbounded' or lo == '-inf' or '-v' in sys.argv or len(p) < 9 else ''))
    table()
    print('\nbase values kept in memory outside the stack: %d' % len(kept))
    for pc, (a, v) in sorted(kept.items()): print('  %08X address %s value %s..%s' % (pc, a and (a[0], f(a[1]), f(a[2])), f(v[1]), f(v[2])))
    print('base values handed to a call: %d' % len(passed))
    for (pc, t), args in sorted(passed.items(), key=str):
        print('  %08X -> %s %s' % (pc, '%08X' % t if t else '?', ' '.join('r%d=%s..%s' % (k, f(v[1]), f(v[2])) for k, v in args.items())))
    print('notes: %d' % len(notes))
    for n in sorted(notes): print('  ' + n)

    if KEEP:
        regs = {}
        for (pc, t), k in held.items(): regs.setdefault(t, set()).update(k)
        print('\ncalls with a base value in r8 to r14: %d, to %d known routines' % (len(held), len([t for t in regs if t])))
        rf = {t: reads_first(t) for t in regs if t}
        print('  routines that read one of r8 to r14 before writing it: ' + (' '.join('%08X:%s' % (t, ','.join('r%d' % x for x in sorted(v))) for t, v in sorted(rf.items()) if v) or 'none'))
        print('  of those, reached with a base value in that register: ' + (' '.join('%08X' % t for t, v in sorted(rf.items()) if v & regs[t]) or 'none'))

    # ---- the chunk models' routines, reached through tables, so not by the walk above
    REC = 0x8C2B598C
    readers = sorted({word(a) for a in range(0x8C0DBD84, 0x8C0DDE00, 4) if LO <= word(a) < HI})
    print('\nchunk polygon routines named in the tables 8C0DBD84..8C0DDE00: %d; the base comes in r5' % len(readers))
    access.clear(); passed.clear(); notes.clear(); kept.clear()
    for e in readers: sizes(e); analyse(e, {5: ('b', 0, 0)})
    done = set(); work = True
    while work:
        work = False
        for (pc, t), args in sorted(passed.items(), key=str):
            key = (t, tuple(sorted(args.items())))
            if t is None or key in done or not LO <= t < HI: continue
            done.add(key); work = True; sizes(t); analyse(t, dict(args)); break
    table()
    for pc, (a, v) in sorted(kept.items()): print('  kept: %08X address %s value %s..%s' % (pc, a, f(v[1]), f(v[2])))
    for n in sorted(notes): print('  note: ' + n)
    writers = [word(0x8C0DBCEC + 8 * i) for i in range(19)]
    print('\nchunk vertex routines (types 20 to 32 hex, table 8C0DBCEC): %d, %d different' % (len(writers), len(set(writers))))
    for e in sorted(set(writers)):
        # the counting loop: a dt whose branch goes back; the destination pointers' change over one pass
        access.clear(); passed.clear(); notes.clear()
        FAKE.clear(); FAKE.update({REC + 28: ('b', 0, 0), REC + 32: ('b', 0, 0), REC + 20: I(0, 32767)})
        sizes(e); st = analyse(e, {4: I(REC), 5: None})
        regs = {pc: s for pc, s in st.items()}
        for pc in sorted(regs):
            o = half(pc)
            if o >> 8 not in (0x8B, 0x8F, 0x89, 0x8D): continue
            back = pc + 4 + 2 * s8(o & 255)
            if back >= pc or back not in regs: continue
            head = {k: ('b', 0, 0) for k, v in enumerate(regs[back].r) if v is not None and v[0] == 'b'}
            access.clear()
            LOOPSTOP.add(back); s2 = analyse_loop(back, head); LOOPSTOP.clear()
            print('  %08X: loop %08X..%08X, count from the record; pointers per pass %s; reach %s' % (e, back, pc,
                  ' '.join('r%d %+d..%+d' % (k, v[1], v[2]) for k, v in sorted(s2.items())),
                  '%X..%X' % (min(v[0] for v in access.values()), max(v[1] for v in access.values())) if access else 'none'))
        for n in sorted(notes): print('    note: ' + n)
