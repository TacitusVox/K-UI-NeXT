#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# The second reader's search for docs/cdda-freestyle-study.md, 2.5: every place in the program that can form an
# address in the CD music reader's area, 8C004000-8C007FFF, or read, write or hand over one.
# usage: python3 -I area_search.py DIR_OF_THE_DISC [LOW HIGH]     (LOW HIGH: another area, as 4000 7FFF)
# It works out the registers along every branch, from every place that is called, stored as a pointer or follows a
# jump. A register holds a number, a range, or "a base in the first 64 KB plus something unknown". A value read from
# the program's own data is taken from the file. What memory holds only while the game runs stays unknown: an address
# made from that is not seen here, and the model covers it for the parts it runs.
# Prints addresses only. The first column says what the place does with the address:
#   F forms it in a register, R reads there, W writes there, C hands it to a call (r4-r7); ? means base plus unknown.
import collections, os, struct, sys
b = open(os.path.join(sys.argv[1], '1ST_READ.BIN'), 'rb').read(); B = 0x8C010000; E = B + len(b); M = 0xFFFFFFFF
LO, HI = (int(x, 16) for x in sys.argv[2:4]) if len(sys.argv) > 3 else (0x4000, 0x7FFF)
EMPTY = (None,) * 16; KEEP = 24        # registers unknown; how many register sets a place may have before they are joined
def u16(a): return b[a - B] | b[a - B + 1] << 8
def u32(a): return struct.unpack_from('<I', b, a - B)[0]
def s8(v): return v - 256 if v & 128 else v
def s16(v): return v - 65536 if v & 32768 else v
def branch12(a, w): return a + 4 + 2 * ((w & 0xFFF) - ((w & 0x800) << 1))

# ---- values: None (unknown), (lowest, highest), or ('B', base): base + unknown
def c(v): return (v & M, v & M)
def isr(v): return v is not None and v[0] != 'B'
def isc(v): return isr(v) and v[0] == v[1]
def lowbase(v): return isc(v) and (v[0] & 0x1FFFFFFF) >> 24 == 0x0C and v[0] & 0xFFFFFF < 0x10000
def add(x, y):
    if isr(x) and isr(y):
        lo, hi = x[0] + y[0], x[1] + y[1]
        return (lo & M, hi & M) if lo >> 32 == hi >> 32 else None
    if x is None and lowbase(y): return ('B', y[0])
    if y is None and lowbase(x): return ('B', x[0])
    if x is not None and x[0] == 'B' and (y is None or isr(y)): return x
    if y is not None and y[0] == 'B' and (x is None or isr(x)): return y
    return None
def addi(x, i):
    if x is None or x[0] == 'B': return x
    if isc(x): return c(x[0] + i)
    return (x[0] + i, x[1] + i) if 0 <= x[0] + i and x[1] + i <= M else None
def shl(x, n):
    if isc(x): return c(x[0] << n)
    return (x[0] << n, x[1] << n) if isr(x) and x[1] << n <= M else None
def shr(x, n): return (x[0] >> n, x[1] >> n) if isr(x) else (0, M >> n)
def data(r, size):                      # what the file holds at a known address
    if not isc(r): return None
    a = r[0] & 0x1FFFFFFF | 0x80000000
    if not B <= a <= E - size: return None
    return c(u32(a) if size == 4 else s16(u16(a)) if size == 2 else s8(b[a - B]))
def in_area(r):                         # any way to name main memory: cached, uncached, mirrored
    return isr(r) and r[1] - r[0] < 0x1000000 and any(
        r[0] <= s + m + HI and r[1] >= s + m + LO for s in range(0x0C000000, 0xE0000000, 0x20000000) for m in range(0, 0x4000000, 0x1000000))

found = {}
def note(kind, a, x, r=''):
    if x is not None and (x[0] == 'B' or in_area(x)): found.setdefault((a, kind + ('?' if x[0] == 'B' else '')), (r, x))

def step(a, regs):                      # one instruction: the registers after it
    w = u16(a); op, n, m, d, i8 = w >> 12, w >> 8 & 15, w >> 4 & 15, w & 15, w & 255; A = regs; reg = list(regs)
    def put(r, v): reg[r] = v; note('F', a, v, f'r{r}')
    def W(x): note('W', a, x)
    def R(x): note('R', a, x)
    if op == 0xE: put(n, c(s8(i8)))
    elif op == 0xD: t = (a + 4 & ~3) + i8 * 4; put(n, c(u32(t)) if t <= E - 4 else None)
    elif op == 9: t = a + 4 + i8 * 2; put(n, c(s16(u16(t))) if t <= E - 2 else None)
    elif op == 7: put(n, addi(A[n], s8(i8)))
    elif op == 6:
        x = A[m]
        if d == 3: put(n, x)
        elif d in (0, 1, 2, 4, 5, 6):
            z = 1 << (d & 3); R(x)
            if d >= 4: put(m, addi(x, z))
            put(n, data(x, z))
        elif d in (0xC, 0xD): k = 255 if d == 0xC else 65535; put(n, x if isr(x) and x[1] <= k else c(x[0] & k) if isc(x) else (0, k))
        elif not isc(x): put(n, None)
        else: v = x[0]; put(n, {0xE: c(s8(v & 255)), 0xF: c(s16(v & 65535)), 0xB: c(-v), 7: c(~v), 9: c(v >> 16 | v << 16),
                                8: c(v & 0xFFFF0000 | (v & 255) << 8 | v >> 8 & 255)}.get(d))
    elif op == 3:
        if d in (0xC, 0xE): put(n, add(A[n], A[m]))
        elif d == 8:
            if isc(A[n]) and isc(A[m]): put(n, c(A[n][0] - A[m][0]))
            elif isc(A[m]): put(n, addi(A[n], -A[m][0]))
            else: put(n, ('B', A[n][0]) if lowbase(A[n]) else None)
        elif d in (4, 0xA): put(n, None)
    elif op == 2:
        x, y = A[n], A[m]; both = isc(x) and isc(y)
        if d == 9: put(n, c(x[0] & y[0]) if both else (0, y[0]) if isc(y) else (0, x[0]) if isc(x) else None)
        elif d == 0xB:
            if both: put(n, c(x[0] | y[0]))
            elif lowbase(x) and y is None: put(n, ('B', x[0]))
            elif lowbase(y) and x is None: put(n, ('B', y[0]))
            elif isr(x) and isr(y) and (isc(x) or isc(y)):
                k, s = (x, y) if isc(x) else (y, x)
                put(n, (k[0] + s[0], k[0] + s[1]) if k[0] & (1 << s[1].bit_length()) - 1 == 0 else None)
            else: put(n, None)
        elif d == 0xA: put(n, c(x[0] ^ y[0]) if both else None)
        elif d in (0, 1, 2): W(x)
        elif d in (4, 5, 6): v = addi(x, -(1 << (d & 3))); W(v); put(n, v)
        elif d == 0xD: put(n, c((y[0] & 0xFFFF) << 16 | x[0] >> 16) if both else None)
    elif op == 1: W(addi(A[n], d * 4))
    elif op == 5: x = addi(A[m], d * 4); R(x); put(n, data(x, 4))
    elif op == 8:
        if n in (0, 1): W(addi(A[m], d << n))
        elif n in (4, 5): x = addi(A[m], d << (n & 3)); R(x); put(0, data(x, 1 << (n & 3)))
    elif op == 0:
        if d in (4, 5, 6): W(add(A[n], A[0]))
        elif d in (0xC, 0xD, 0xE): x = add(A[m], A[0]); R(x); put(n, data(x, 1 << (d & 3)))
        elif d in (2, 0xA) or d == 9 and m == 2: put(n, None)
        elif d == 3 and m in (9, 0xA, 0xB, 0xC): W(A[n])                            # cache lines, and a store with one
        elif d == 0xF: put(n, addi(A[n], 4)); put(m, addi(A[m], 4))
    elif op == 4:
        left = {0x00: 1, 0x20: 1, 0x08: 2, 0x18: 8, 0x28: 16}; right = {0x01: 1, 0x09: 2, 0x19: 8, 0x29: 16}
        if i8 in left: put(n, shl(A[n], left[i8]))
        elif i8 in right: put(n, shr(A[n], right[i8]))
        elif i8 == 0x21: put(n, c((A[n][0] - ((A[n][0] >> 31) << 32)) >> 1) if isc(A[n]) else None)
        elif d in (0xC, 0xD):                                                       # shift by a register
            x, s = A[n], A[m]; k = s[0] - ((s[0] >> 31) << 32) if isc(s) else None
            if k is None: put(n, None)
            elif k >= 0: put(n, shl(x, k & 31))
            elif isc(x): v = x[0] - ((x[0] >> 31) << 32) if d == 0xC else x[0]; put(n, c(v >> (-k & 31 or 32)))
            else: put(n, shr(x, -k & 31 or 32) if d == 0xD else None)
        elif i8 == 0x10: put(n, addi(A[n], -1) if isc(A[n]) or not isr(A[n]) else None)
        elif i8 in (4, 5, 0x24, 0x25): put(n, None)
        elif d in (2, 3): v = addi(A[n], -4); W(v); put(n, v)
        elif d in (6, 7): R(A[n]); put(n, addi(A[n], 4))
        elif i8 == 0x1B: W(A[n])
    elif op == 0xC:
        x = A[0]
        if n == 7: put(0, c((a + 4 & ~3) + i8 * 4))
        elif n == 9: put(0, c(x[0] & i8) if isc(x) else (0, i8))
        elif n in (0xA, 0xB): put(0, None if not isc(x) else c(x[0] | i8 if n == 0xB else x[0] ^ i8))
        elif n in (4, 5, 6): put(0, None)
    elif op == 0xF:
        if d == 0xA: W(A[n])
        elif d == 0xB: v = addi(A[n], -4); W(v); put(n, v)
        elif d == 7: W(add(A[n], A[0]))
        elif d == 8: R(A[m])
        elif d == 9: R(A[m]); put(m, addi(A[m], 4))
        elif d == 6: R(add(A[m], A[0]))
    return tuple(reg)

def is_call(w): return w >> 12 == 0xB or w & 0xF0FF in (0x400B, 0x0003)              # bsr, jsr, bsrf
def is_return(w): return w in (0x000B, 0x002B)
def hand_over(a, reg):                  # a call: its arguments, and what it leaves of the registers
    for r in range(4, 8): note('C', a, reg[r], f'r{r}')
    return EMPTY[:8] + tuple(reg[8:])

states = collections.defaultdict(set); work = []; visited = set()
def push(a, reg):
    s = states[a]
    if not B <= a < E - 1 or reg in s: return
    if len(s) >= KEEP:
        reg = tuple(reg[i] if all(x[i] == reg[i] for x in s) else None for i in range(16))
        if reg in s or len(s) >= KEEP + 16: return
    s.add(reg); work.append((a, reg))
def seen(a, reg):                       # going on to the next place: true if it was there with these registers
    s = states.get(a)
    if a not in starts and s is None: return False
    if s is None: s = states[a]
    if reg in s or len(s) >= KEEP + 16: return True
    s.add(reg); return False
def go(a, reg):
    visited.add(a); return step(a, reg)
def follow():
    while work:
        a, reg = work.pop()
        while B <= a < E - 3:
            w = u16(a)
            if is_return(w) or w & 0xF0FF == 0x0023: go(a + 2, reg); break           # a return; a jump table (its cases start on their own)
            if w >> 12 == 0xA: push(branch12(a, w), go(a + 2, reg)); break
            if w & 0xF0FF == 0x402B:
                t = reg[w >> 8 & 15]; reg = go(a + 2, reg); hand_over(a, reg)
                if isc(t) and B <= t[0] < E: push(t[0], reg)
                break
            if is_call(w): reg = hand_over(a, go(a + 2, reg)); a += 4; states[a]
            elif w >> 8 in (0x89, 0x8B, 0x8D, 0x8F):
                slot = w >> 8 >= 0x8D
                if slot: reg = go(a + 2, reg)
                push(a + 4 + 2 * s8(w & 255), reg); a += 4 if slot else 2; states[a]
            else: reg = go(a, reg); a += 2
            if seen(a, reg): break
def straight():                         # once through the memory: a jump keeps the registers, so the cases of a jump table get them
    reg = EMPTY; after = None
    for a in range(B, E - 3, 2):
        w = u16(a); reg = step(a, reg)
        if after == 'call': reg = hand_over(a - 2, reg)
        elif after == 'return': reg = EMPTY
        after = 'call' if is_call(w) else 'return' if is_return(w) else None

starts = {B} | {v for i in range(0, len(b) - 3, 4) for v in struct.unpack_from('<I', b, i) if B <= v < E and not v & 1}
for a in range(B, E - 1, 2):
    w = u16(a)
    if w >> 12 == 0xB: starts.add(branch12(a, w))
    if is_return(w) or w >> 12 == 0xA or w & 0xF0FF in (0x402B, 0x0023): starts.add(a + 4)
for a in sorted(starts): push(a, EMPTY)
follow(); straight()
def top(x): return x[1] >> 24           # of the base, or of the highest value
hits = [(a, k, r, x) for (a, k), (r, x) in sorted(found.items())]
def named(x): return top(x) & 0x9C == 0x8C or top(x) & 0xFC == 0x0C       # the ways a program names main memory
text = sorted({a for a, k, r, x in hits if not named(x)}); hits = [h for h in hits if named(h[3])]
def places(kind): return ' '.join(f'{a:08X}' for a, k, r, x in hits if k == kind) or 'none'
print(f'area 8C{LO:06X}-8C{HI:06X}: {len(starts)} starts, {len(visited)} places worked through, {len(hits)} hits')
print(f'writes there: {places("W")}; writes to a low base plus unknown: {places("W?")}')
if text: print(f'left out: {len(text)} places between {text[0]:08X} and {text[-1]:08X}, where the value is text of the program, not an address')
for a, k, r, x in hits: print(f'{k:2s} {a:08X} {r:3s} ' + (f'{x[1]:08X} + unknown' if x[0] == 'B' else f'{x[0]:08X}' + (f'-{x[1]:08X}' if x[1] != x[0] else '')))
