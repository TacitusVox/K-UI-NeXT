# SPDX-License-Identifier: GPL-3.0-only
# Group E round 3 study: short facts from one program, read in place. Counts of the uniform Maple SDK body's
# opening pair (9028 63E2), and the SDK library version strings (pd/Ver/Build lines). No program bytes besides.
# usage: python3 -I peek.py PROGRAM
import re, sys
p = open(sys.argv[1], 'rb').read()
w = lambda o: p[o] | p[o+1] << 8
pair = [o for o in range(0, len(p) - 4, 2) if w(o) == 0x9028 and w(o+2) == 0x63e2]
print('bytes', len(p), 'pair 9028/63E2 at', ['%08X' % (0x8c010000 + o) for o in pair][:8], 'count', len(pair))
seen = set()
for m in re.finditer(rb'[ -~]{6,80}', p):
    s = m.group().decode()
    if re.search(r'(pd ?\d\.\d\d|Ver ?\d|Build:|Library|SDK|Maple|maple|19\d\d\.\d\d|20\d\d\.\d\d)', s) and s not in seen:
        seen.add(s); print('%08X' % (0x8c010000 + m.start()), s)
