# SPDX-License-Identifier: GPL-3.0-only
# For one program: aligned words that name main RAM at or above the program's
# end (8C/AC aliases), and which of them code loads (a PC-relative mov.l whose
# literal is that word, at a site in the code, which starts at the entry's
# jump target). Words below the code (the data area) are printed with their
# place; words inside the code that no load names are only counted. Each
# printed word is set against 8C9B0680, where the vertex buffer starts after
# the design's cut (rows.txt).
# usage: python3 -I above.py PROGRAM
import os, sys, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sh4 import Image, lit_addr
data = open(sys.argv[1], 'rb').read()
img = Image(data); B = img.base; end = B + len(data)
code = None
for pc in range(B, B + 0x40, 2):
    op = img.h16(pc)
    if op >> 8 == 0xd0 and img.h16(pc + 2) == 0x402b:
        code = img.h32(lit_addr(pc, op)); break
loaded = {}
for o in range(0, len(data) - 1, 2):
    op = struct.unpack_from('<H', data, o)[0]
    if op >> 12 == 0xd:
        loaded.setdefault(lit_addr(B + o, op), []).append(B + o)
hits = {}
for o in range(0, len(data) - 3, 4):
    w = struct.unpack_from('<I', data, o)[0]
    if (w & 0xe0000000) in (0x80000000, 0xa0000000) and (end & 0x1fffffff) <= (w & 0x1fffffff) < 0x0d000000:
        hits.setdefault(w, []).append(B + o)
print('program %08x..%08x, code from %08x' % (B, end, code))
used = []
for w in sorted(hits):
    sites = [s for a in hits[w] for s in loaded.get(a, []) if s >= code]
    if sites: used.append((w, sites))
print('distinct 8C/AC words naming RAM at or above the end: %d; loaded by code: %d' % (len(hits), len(used)))
for w, sites in used:
    print('  %08x loaded at %s' % (w, ' '.join('%08x' % s for s in sites)))
done = {w for w, _ in used}
data = [(w, a) for w in sorted(hits) if w not in done for a in hits[w] if a < code]
print('in the data area (below the code): %d' % len(data))
for w, a in data:
    print('  %08x at %08x' % (w, a))
rest = [w for w in hits if w not in done and all(a >= code for a in hits[w])]
print('in the code with no load naming them: %d' % len(rest))
CUT = 0x0c9b0680
shown = [w for w, _ in used] + [w for w, _ in data]
print('every printed word at or above 8C9B0680: %s' % ('yes' if all((w & 0x1fffffff) >= CUT for w in shown) else 'NO'))
