#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""SCI route re-bind spec: do two startup programs hold the same routines?
For each RANGE (start:stop, P1 addresses in program A), finds where the same
routine lies in program B and compares the two a 16-bit word at a time.
A word pair that differs is counted as "an address moved" when the 32-bit
words around it are program addresses that differ by the routine's own
shift or by a shift already seen; anything else is "other".
Prints addresses and counts only, no program bytes.
usage: python3 -I same_routines.py PROGRAM_A PROGRAM_B RANGE... [--base 8c010000]"""
import sys, struct
args = sys.argv[1:]; base = 0x8c010000
if '--base' in args:
    i = args.index('--base'); base = int(args[i + 1], 16); del args[i:i + 2]
a = open(args[0], 'rb').read(); b = open(args[1], 'rb').read()
def is_addr(v, n): return base <= v < base + n + 0x1000000
shifts = set()
for rng in args[2:]:
    s, e = (int(x, 16) for x in rng.split(':'))
    so, eo = s - base, e - base
    blob = a[so:eo]
    # Anchor: the longest head of the routine that occurs exactly once in B.
    at = -1
    for n in (64, 48, 32, 24, 16, 12, 8):
        key = blob[:n]
        first = b.find(key)
        if first >= 0 and b.find(key, first + 2) < 0:
            at = first; anchor = len(key); break
    if at < 0:
        print('%08x:%08x not found in B (no unique head of 8 to 64 bytes)' % (s, e)); continue
    shift = at - so; shifts.add(shift)
    same = moved = other = 0; others = []
    o = 0
    while o < len(blob):
        wa = blob[o:o + 2]; wb = b[at + o:at + o + 2]
        if wa == wb: same += 1; o += 2; continue
        # a differing word: look at the aligned 32-bit word that holds it
        q = ((so + o) & ~3) - so
        if 0 <= q and q + 4 <= len(blob):
            va = struct.unpack_from('<I', blob, q)[0]; vb = struct.unpack_from('<I', b, at + q)[0]
            if is_addr(va, len(a)) and is_addr(vb, len(b)):
                shifts.add(vb - va) if abs(vb - va) < 0x10000 else None
                moved += 1; o += 2; continue
        other += 1; others.append(s + o); o += 2
    print('%08x:%08x in A is at %08x in B (shift %+#x, head of %d bytes unique): %d words same, %d in moved addresses, %d other%s'
          % (s, e, base + at, shift, anchor, same, moved, other,
             (' at ' + ' '.join('%08x' % x for x in others[:12])) if others else ''))
print('address shifts seen between A and B: ' + ' '.join('%+#x' % x for x in sorted(shifts)))
