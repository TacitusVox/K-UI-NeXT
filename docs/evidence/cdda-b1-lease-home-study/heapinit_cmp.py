#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""B1 lease-home study: do the block-heap initializers do the same thing in every program?

usage: python3 -I heapinit_cmp.py memory-facts.txt < id<TAB>path lines

For each program that memory_facts.py found a block-heap initializer in, reads that routine
in place (never copied) up to its RTS and delay slot, and compares it instruction by
instruction with the first one, with PC-relative displacement fields masked. Prints only
ids, addresses, counts and verdicts. No game bytes are printed."""
import re, struct, sys

BASE = 0x8C010000

def w16(b, a):
    o = (a & 0x1FFFFFFF) - (BASE & 0x1FFFFFFF)
    return struct.unpack_from('<H', b, o)[0] if 0 <= o and o + 2 <= len(b) else None

def norm(op):
    if op & 0xF000 in (0xD000, 0x9000): return op & 0xFF00      # MOV.L / MOV.W @(disp,PC)
    if op & 0xF000 in (0xA000, 0xB000): return op & 0xF000      # BRA / BSR
    if op & 0xFF00 in (0x8900, 0x8B00, 0x8D00, 0x8F00, 0xC700): return op & 0xFF00  # BT/BF(/S), MOVA
    return op

def routine(b, a, limit=200):
    ops = []
    for i in range(limit):
        op = w16(b, a + 2 * i)
        if op is None: return None
        ops.append(op)
        if op == 0x000B:
            ops.append(w16(b, a + 2 * i + 2)); return ops
    return None

inits = {}
cur = None
for line in open(sys.argv[1]):
    m = re.match(r'== (\S+)', line)
    if m: cur = m.group(1).split('-')[0]; continue
    m = re.match(r'block-heap initializer shape: ([0-9A-F]{8})', line)
    if m and cur: inits[cur] = int(m.group(1), 16)
paths = dict(l.rstrip('\n').split('\t', 1) for l in sys.stdin if '\t' in l)
ref = None
for full, path in sorted(paths.items(), key=lambda kv: (len(kv[0].split('-')[0]), kv[0])):
    i = full.split('-')[0]
    if i not in inits: continue
    b = open(path, 'rb').read(); a = inits[i]; ops = routine(b, a)
    if ops is None: print(f"{i} {a:08X}: no RTS within 200 instructions"); continue
    st = sum(1 for o in ops if (o & 0xF000) == 0x1000 or (o & 0xF00F) in (0x2000, 0x2001, 0x2002, 0x2004, 0x2005, 0x2006))
    jsr = sum(1 for o in ops if (o & 0xF0FF) == 0x400B)
    back = sum(1 for o in ops if (o & 0xFF00) in (0x8900, 0x8B00, 0x8D00, 0x8F00) and (o & 0x80))
    n = [norm(o) for o in ops]
    if ref is None:
        ref = (i, n)
        print(f"{i} {a:08X}: {len(ops)} instructions to RTS and its slot; stores {st}; JSR {jsr}; backward branches {back} (reference)")
    else:
        diff = sum(1 for x, y in zip(n, ref[1]) if x != y) + abs(len(n) - len(ref[1]))
        print(f"{i} {a:08X}: {len(ops)} instructions; stores {st}; JSR {jsr}; backward branches {back}; "
              f"same as {ref[0]} with PC-relative fields masked: {'yes' if diff == 0 else 'no'} ({diff} differ)")
