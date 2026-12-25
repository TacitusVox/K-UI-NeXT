# SPDX-License-Identifier: GPL-3.0-only
# Whether the design's memory-fit edits (rows.txt) touch any byte the VGA
# catalog's spans for the same program write. Reads the catalog source and
# rows.txt only; no program bytes.
# usage: python3 -I -B vga_overlap.py include/kui/game_vga_catalog.inc rows.txt
import re, sys

cat = open(sys.argv[1]).read()
rows = open(sys.argv[2]).read()
# Profile table: product, version, area, bytes, ..., span array name.
prof = re.findall(r'\{"([^"]+)", "(V[0-9.]+)", \'(.)\', ([0-9]+)u, 0,\s*NULL, 0,\s*"[0-9a-f]{64}", 0,\s*(kui_vga_[a-z_]+), sizeof', cat)
spans = {}
for name, body in re.findall(r'static const struct kui_game_vga_span (kui_vga_[a-z_]+)\[\] = \{(.*?)\};', cat, re.S):
    spans[name] = [(int(o, 16), int(n)) for o, n in re.findall(r'\{0x([0-9a-f]+)u,\s*([0-9]+),', body)]
edits = {}
for block in rows.split('######## ')[1:]:
    head = block.split('\n', 1)[0]
    size = int(re.search(r'^bytes ([0-9]+)', block, re.M).group(1))
    edits[size] = (head, [int(o, 16) for o in re.findall(r'\{0x([0-9a-f]+), 0x[0-9a-f]{4}, 0x[0-9a-f]{4}\}', block)])
for size in sorted(edits):
    head, offs = edits[size]
    match = [p for p in prof if int(p[3]) == size]
    if not match:
        print('%s: no VGA profile of this size' % head); continue
    p = match[0]; sp = spans[p[4]]
    hit = [(o, s, n) for o in offs for s, n in sp if s < o + 2 and o < s + n]
    print('%s: VGA profile "%s" %s %s, %d spans %s; %d memory-fit halfwords %s; overlaps: %s' % (
        head, p[0], p[1], p[2], len(sp), ' '.join('%06x+%d' % s for s in sp), len(offs),
        ' '.join('%06x' % o for o in offs), ' '.join('%06x' % h[0] for h in hit) if hit else 'none'))
