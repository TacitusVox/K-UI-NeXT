# Option B, host check 2 (docs/cdda-sakatsuku-option-b.md): every aligned 32-bit word in each of
# the 426 programs whose RAM address (any of the P0/P1/P2 aliases) falls in the range B1 newly
# needs (8CE69868..8CE6F6E8), and, for comparison, in the range it frees (8CE95F60..8CED3728).
# A word is not proof of a write: it may be data, or used only after the stage is dead. It finds
# only fixed addresses, not computed ones. Prints titles, counts and addresses, never game bytes.
# usage: B2_CORPUS=... python3 -I litscan.py SWEEP_JSON   (the diagnosis's sweep.json, for routes)
import json, os, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'cdda-b2-study-2026-12-05'))
import corpus
sweep = json.load(open(sys.argv[1]))
RANGES = (('newly needed', 0x8CE69868, 0x8CE6F6E8), ('freed', 0x8CE95F60, 0x8CED3728))
C = corpus.load()
def taken(i):
    c = (sweep.get(i) or {}).get('cdda') or {}
    return bool(c.get('ok') and not c.get('overlaps_program') and not c.get('small'))
hits = {n: [] for n, a, b in RANGES}
for i, c in C.items():
    data = open(c['path'], 'rb').read()
    found = {n: set() for n, a, b in RANGES}
    for off in range(0, len(data) - 3, 4):
        w = struct.unpack_from('<I', data, off)[0]
        if (w >> 29) not in (0, 4, 5):
            continue
        p = (w & 0x1fffffff) | 0x80000000
        for n, a, b in RANGES:
            if a <= p < b:
                found[n].add(p)
    for n in found:
        if found[n]:
            hits[n].append((i, c['title'], taken(i), sorted(found[n])))
print('programs scanned: %d; taken by the CD music reader (pass K-UI\'s pool checks): %d'
      % (len(C), sum(taken(i) for i in C)))
for n, a, b in RANGES:
    h = hits[n]
    al = [(i, t) for i, _, t, vals in h if any(v % 4 == 0 for v in vals)]
    print('\n%s range %08X..%08X, 4-byte-aligned values only: %d programs, %d taken by the CD music reader: %s'
          % (n, a, b, len(al), sum(t for _, t in al), ' '.join(i.split('-')[0] for i, t in al if t)))
for n, a, b in RANGES:
    h = hits[n]
    print('\n%s range %08X..%08X: %d programs hold such a word, %d of them taken by the CD music reader'
          % (n, a, b, len(h), sum(t for _, _, t, _ in h)))
    for i, title, t, vals in h:
        print('  %-5s %-44s %s' % ('TAKEN' if t else '-', i[:44], ' '.join('%08x' % v for v in vals[:6])
                                    + (' +%d' % (len(vals) - 6) if len(vals) > 6 else '')))
