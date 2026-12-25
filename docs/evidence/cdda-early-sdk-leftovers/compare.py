# SPDX-License-Identifier: GPL-3.0-only
# Compares two launch-check runs over the 426 row by row: first and repeat result, record digest and log lines.
# usage: python3 -I compare.py BASE.jsonl CHANGED.jsonl
import json,sys
a={json.loads(l)['id']:json.loads(l) for l in open(sys.argv[1])}
b={json.loads(l)['id']:json.loads(l) for l in open(sys.argv[2])}
assert set(a)==set(b)
key=lambda r:[(r[k].get('result'),r[k].get('record'),tuple(r[k].get('lines',[]))) for k in ('first','repeat')]
d=[i for i in sorted(a,key=lambda k:int(k.split('-')[0])) if key(a[i])!=key(b[i])]
print('rows %d, rows that differ %d'%(len(a),len(d)))
for i in d:
    for k in ('first','repeat'):
        print('%s %s: %s -> %s | %s'%(i,k,a[i][k]['result'],b[i][k]['result'],' | '.join(b[i][k].get('lines',[])[-1:])))
