# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1b study: compare two driver censuses (the diagnosis's drivers426.c, compiled from the base
# tree and from the prototype with KUI_NATIVE_EARLY_P2_FORM2=1) program by program. Prints the family counts of each
# and every program whose discovery differs. Addresses and results only.
# usage: python3 -I cmp_drivers.py BASE.jsonl PROTO.jsonl
import json, sys, collections
a = [json.loads(l) for l in open(sys.argv[1])]; b = [json.loads(l) for l in open(sys.argv[2])]
assert len(a) == len(b) and all(x['path'] == y['path'] for x, y in zip(a, b))
for name, rows in (('base', a), ('proto', b)):
    c = collections.Counter((r.get('discovery'), r.get('family')) for r in rows)
    print(name, len(rows), ' '.join('(discovery %s, family %s) %d' % (k[0], k[1], v) for k, v in sorted(c.items(), key=str)))
n = 0
for x, y in zip(a, b):
    if x != y:
        n += 1
        d = sorted(k for k in set(x) | set(y) if x.get(k) != y.get(k))
        print(x['path'].split('/')[1], '; '.join('%s %s -> %s' % (k, x.get(k), y.get(k)) for k in d))
print('programs differing', n)
