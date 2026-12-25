#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check 1's comparison: two kspeed_route.sh outputs, row by row, every field of both launches and the card files,
leaving out only scan_entries (present with the index on) and shadow_failures. Prints the differing rows, READY counts
per launch, and the index sizes. usage: cmp_on_off.py OFF.jsonl ON.jsonl"""
import json, sys
def load(p): return [json.loads(l) for l in open(p)]
def strip(r):
    r = dict(r); r.pop('shadow_failures', None)
    for k in ('first', 'repeat'):
        if k in r: r[k] = {a: b for a, b in r[k].items() if a != 'scan_entries'}
    return r
off, on = load(sys.argv[1]), load(sys.argv[2])
assert [r['id'] for r in off] == [r['id'] for r in on], 'row ids differ'
diff = [a['id'] for a, b in zip(off, on) if strip(a) != strip(b)]
print('rows %d; differing rows %d%s' % (len(off), len(diff), (': ' + ' '.join(diff)) if diff else ''))
for k in ('first', 'repeat'):
    res = {}
    for r in on: res[r[k]['result']] = res.get(r[k]['result'], 0) + 1
    print(k, ' '.join('%s %d' % kv for kv in sorted(res.items())))
sizes = sorted(r['first'].get('scan_entries', 0) for r in on)
if sizes and 'scan_entries' in on[0]['first']:
    built = [s for s in sizes if s]
    print('index built on first launch: %d of %d; entries median %d max %d' % (len(built), len(sizes),
          built[len(built) // 2] if built else 0, max(sizes)))
shadow = [r.get('shadow_failures') for r in on if 'shadow_failures' in r]
if shadow: print('shadow failures (cumulative, last row per process): max %d' % max(shadow))
sys.exit(1 if diff else 0)
