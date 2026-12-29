# SPDX-License-Identifier: GPL-3.0-only
"""Compare two runs of the launch check (route_build.sh's program), before and after. Every field is compared; every
program with a difference is printed. usage: sweep_compare.py BEFORE.jsonl AFTER.jsonl"""
import collections
import json
import sys
a, b = ({r['id']: r for r in map(json.loads, open(f))} for f in sys.argv[1:3])
assert a.keys() == b.keys()
for t, d in (('before', a), ('after', b)):
    print(t, len(d), 'programs; first', dict(collections.Counter(r['first']['result'] for r in d.values())),
          'repeat', dict(collections.Counter(r['repeat']['result'] for r in d.values())))
moved = [i for i in sorted(a) if a[i] != b[i]]
print(len(moved), 'programs differ in any field;',
      sum(any(a[i][k]['result'] != b[i][k]['result'] for k in ('first', 'repeat')) for i in moved), 'in the answer')
for i in moved:
    print('*', i, a[i]['bytes'])
    for k in ('first', 'repeat'):
        x, y = a[i][k], b[i][k]
        print('   ', k, x['result'], '->', y['result'], '| differ:', ' '.join(sorted(n for n in x.keys() | y.keys() if x.get(n) != y.get(n))) or 'nothing')
        for t, r in (('before', x), ('after', y)):
            print('      ', t, r.get('record', '-')[:16], ' / '.join(r['lines'] + [n for n in r.get('native', []) if n not in r['lines']]))
