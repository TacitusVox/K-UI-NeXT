#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study (host only): the three corpus runs. PROD is the production harness (bd_gates3.c) from the
production sources; OFF and ON are rows_gates.c from the prototype sources, the flag not asked and asked.
Each is docs/evidence/cdda-groups-b-d-after-e1/run_all.py's output over the 426 programs.
usage: corpus_compare.py PROD.json OFF.json ON.json"""
import hashlib, json, sys
names = sys.argv[1:4]
prod, off, on = [json.load(open(f)) for f in names]
assert len(prod) == len(off) == len(on) == 426
strip = lambda g: {k: v for k, v in g.items() if k != 'record_call'}
same = sum(1 for k in prod if prod[k]['gates'] == strip(off[k]['gates']))
print('1. production harness vs prototype sources with the flag not asked (ignoring the added record_call '
      'field): identical in %d of 426' % same)
diff = sorted(k for k in off if off[k]['gates'] != on[k]['gates'])
print('2. prototype, flag not asked vs asked: programs that differ: %d' % len(diff))
h8 = lambda x: '%08x' % x
for k in diff:
    a, b = off[k]['gates'], on[k]['gates']
    print('   %-46s record %s -> %s  pool %s+%s  layout rule %s  replay %s encode %s placed %s proof %s overlap %s '
          'small %s meets_stage %s' % (k[:46], a.get('record'), b.get('record'), h8(b['pool']), h8(b['pool_bytes']),
          b.get('layout_rule'), b.get('replay'), b.get('encode'), b.get('placed'), b.get('proof'), b.get('overlap'),
          b.get('small'), b.get('meets_stage')))
rec = lambda d: sum(1 for k in d if d[k]['gates'].get('record'))
bad = [k for k in on if on[k]['gates'].get('record') and not (on[k]['gates'].get('replay') and on[k]['gates'].get('encode'))]
print('3. records: production %d, prototype without the flag %d, with the flag %d; a record that fails K-UI\'s '
      'replay or encode: %d' % (rec(prod), rec(off), rec(on), len(bad)))
for f in names:
    print('   %s %s' % (f.split('/')[-1], hashlib.sha256(open(f, 'rb').read()).hexdigest()))
