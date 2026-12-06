#!/usr/bin/env python3
"""B1 build round (docs/cdda-sakatsuku-option-b.md): the BSS objects that steps 3 and 5 name
(late2.py's late-set.txt and pre-set.txt on the B1 stage), checked against the live limit.
An object counts as named when a reached instruction loads a literal inside it; the one literal
expected inside a moved buffer is the limit itself, which allocation_safe passes as a number.
usage: limitcheck.py STAGE.NM LIMIT_HEX late-set.txt pre-set.txt"""
import re, sys
nm, limit, sets = sys.argv[1], int(sys.argv[2], 16), sys.argv[3:]
MOVED = ['_native_persist_read_cache', '_scramble_index', '_native_persist_work', '_raw_boot',
         '_smash_fat_read_cache']
syms = {}
for line in open(nm):
    p = line.split()
    if len(p) == 4: syms[p[3]] = (int(p[0], 16), int(p[1], 16))
    elif len(p) == 3: syms[p[2]] = (int(p[0], 16), 0)
live = syms['__retail_stage_live_end'][0]; end = syms['__retail_stage_bss_end'][0]
print('live end %08x, BSS end %08x, limit %08x' % (live, end, limit))
for m in MOVED:
    a, s = syms[m]
    print('moved %-28s %08x..%08x %s' % (m, a, a + s, 'after the live end' if a >= live else 'BELOW THE LIVE END'))
bad = 0
for path in sets:
    lines = open(path).read().split('\n')
    i = next(k for k, l in enumerate(lines) if l.startswith('BSS objects named by reached code'))
    rows = []
    for l in lines[i + 1:]:
        m = re.match(r'\s+([0-9a-f]{8})\s+([0-9a-f]+)\s+(\S+)\s+(.*)', l)
        if not m: break
        rows.append((int(m.group(1), 16), int(m.group(2), 16), m.group(3), m.group(4)))
    above = [r for r in rows if r[0] + r[1] > limit]
    print('%s: %d objects named; ending at or below the limit: %d' % (path.split('/')[-1], len(rows), len(rows) - len(above)))
    for a, s, n, who in above:
        why = 'the limit constant in _allocation_safe' if n in MOVED and who.strip() == '_allocation_safe' \
            and a <= limit < a + s else 'UNEXPLAINED'
        if why == 'UNEXPLAINED': bad += 1
        print('  above: %08x %6x %-28s by %s -> %s' % (a, s, n, who.strip(), why))
print('result:', 'PASS' if bad == 0 else 'FAIL (%d unexplained)' % bad)
sys.exit(1 if bad else 0)
