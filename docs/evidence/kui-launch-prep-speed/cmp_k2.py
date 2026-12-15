#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""K2's comparison (docs/kui-launch-prep-speed-spec.md 9.5): two kspeed_route.sh outputs of the K2 tree, listing off
(-DKUI_NATIVE_GMCACHE_LIST=0) and on (=1). Every field of both launches and the card files must match, including the
names asked in order (asked, asked_digest: a skipped name is still recorded), the card's opens and record bytes read;
only card_stats may differ, by exactly the names skipped. Prints the skipped names per launch.
usage: cmp_k2.py OFF.jsonl ON.jsonl"""
import json, sys
def load(p): return [json.loads(l) for l in open(p)]
off, on = load(sys.argv[1]), load(sys.argv[2])
assert [r['id'] for r in off] == [r['id'] for r in on], 'row ids differ'
diff, bad, skipped = [], [], {'first': [], 'repeat': []}
hits = 0
for a, b in zip(off, on):
    a, b = dict(a), dict(b)
    for k in ('first', 'repeat'):
        x, y = dict(a[k]), dict(b[k])
        x.pop('scan_entries', None); y.pop('scan_entries', None)
        s = y.pop('gmcache_skipped')
        if x.pop('card_stats') != y.pop('card_stats') + s: bad.append(a['id'] + ' ' + k)
        skipped[k].append(s)
        if y.get('hit'): hits += 1
        a[k], b[k] = x, y
    if a != b: diff.append(a['id'])
print('rows %d; differing rows %d%s; f_stat count off != on + skipped: %d%s' % (
    len(off), len(diff), (': ' + ' '.join(diff[:20])) if diff else '', len(bad), (': ' + ' '.join(bad[:20])) if bad else ''))
for k in ('first', 'repeat'):
    v = skipped[k]
    res = {}
    for r in on: res[r[k]['result']] = res.get(r[k]['result'], 0) + 1
    print('%s: %s; names skipped total %d, launches with a skip %d, max %d' % (
        k, ' '.join('%s %d' % kv for kv in sorted(res.items())), sum(v), sum(1 for x in v if x), max(v)))
print('repeat hits (same opens and record bytes read as without the listing): %d' % hits)
sys.exit(1 if diff or bad else 0)
