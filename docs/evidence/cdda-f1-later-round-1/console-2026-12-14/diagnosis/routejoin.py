# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1, console result of 14 December 2026 (Vigilante 8's stop): which programs the CD music
# route admits (READY) with a driver whose lock pointer is cached (family 2) while normscan.py finds a store of the
# P2 alias into that driver's lock cell. Joins normscan's output with the round's own launch check over the 426
# (check 4: the delivered K-UI with the new reader's word, and the base K-UI with the accepted reader's word).
# Reads only those JSON files; prints ids, families and counts.
# usage: python3 -I routejoin.py NORMALIZERS.jsonl ROUTE-ROUND1.jsonl ROUTE-BASE.jsonl
import sys, json, collections
norm = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[1])}
def rows(path):
    return {r['id']: r for r in (json.loads(l) for l in open(path))}
new, base = rows(sys.argv[2]), rows(sys.argv[3])
ready = [i for i, r in new.items() if r.get('result') == 'READY']
by_family = collections.Counter(new[i].get('driver_family') for i in ready)
print(json.dumps({'ready_round1': len(ready), 'ready_base': sum(r.get('result') == 'READY' for r in base.values()),
                  'ready_round1_by_driver_family': {str(k): v for k, v in sorted(by_family.items())}}))
for i in sorted(norm):
    n = norm[i]
    if n.get('family') != 2 or not n.get('normalizer_stores'):
        continue
    a, b = new.get(i, {}), base.get(i, {})
    if 'READY' in (a.get('result'), b.get('result')):
        print(json.dumps({'id': i, 'normalizer_stores': n['normalizer_stores'],
                          'round1': a.get('result'), 'round1_driver_family': a.get('driver_family'),
                          'round1_stored': a.get('stored'), 'base': b.get('result'), 'base_stored': b.get('stored')}))
