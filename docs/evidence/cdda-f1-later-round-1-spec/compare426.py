# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds, round 1 spec: two route426 outputs row by row, the module word aside (it is the module's, not
the row's). Prints READY counts, the module words, and every field that differs in a changed row.
usage: compare426.py BASE.jsonl NEW.jsonl"""
import json, sys
a = [json.loads(l) for l in open(sys.argv[1])]; b = [json.loads(l) for l in open(sys.argv[2])]
assert [x['id'] for x in a] == [x['id'] for x in b] and len(a) == 426
print('READY before %d after %d' % (sum(x['result'] == 'READY' for x in a), sum(x['result'] == 'READY' for x in b)))
print('module words', sorted(set((x['published'], y['published']) for x, y in zip(a, b))))
n = 0
for x, y in zip(a, b):
    dx = {k: v for k, v in x.items() if k != 'published'}; dy = {k: v for k, v in y.items() if k != 'published'}
    if dx != dy:
        n += 1; print('%s: %s -> %s' % (x['id'], x['result'], y['result']))
        for k in sorted(set(dx) | set(dy)):
            if dx.get(k) != dy.get(k) and k != 'result':
                print('    %s: %s -> %s' % (k, json.dumps(dx.get(k)), json.dumps(dy.get(k))))
print('rows changed:', n, 'of', len(a))
