# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1b study: compare two route-row files (route_run.sh outputs) program by program.
# Prints the result counts of each file and every program whose row differs (result, family, record, replay,
# stored, log). Rows hold no program bytes.
# usage: python3 -I cmp_rows.py A.jsonl B.jsonl
import json, sys, collections
def load(p):
    return {r['id']: r for r in (json.loads(l) for l in open(p))}
a, b = load(sys.argv[1]), load(sys.argv[2])
assert sorted(a) == sorted(b)
for name, rows in (('A', a), ('B', b)):
    c = collections.Counter(r['result'] for r in rows.values())
    print(name, len(rows), ' '.join('%s %d' % kv for kv in sorted(c.items())))
keys = ('result', 'driver_family', 'heap_family', 'exit_family', 'kind', 'record', 'replay', 'stored', 'pool', 'pool_bytes', 'log', 'text', 'standalone')
n = 0
for i in sorted(a):
    d = [k for k in keys if a[i].get(k) != b[i].get(k)]
    if d:
        n += 1
        print(i, '; '.join('%s %s -> %s' % (k, a[i].get(k), b[i].get(k)) for k in d))
print('rows differing', n)
