# SPDX-License-Identifier: GPL-3.0-only
# S4 spec step 0 (docs/cdda-s4-family-reuse-spec.md 5.5, 8 check 7): compares stage-check outputs (stage_f2b.sh JSONL; each row
# a record digest and the stage's answers). The first file is the baseline (fix A1's check 7 at 8CED8188, made with
# 75805fbde542); the others are this step's runs with the S4 prototype reader's word at the base end and at the
# prototype's end. Prints counts only. usage: python3 -I stage_compare.py BASE.jsonl RUN.jsonl [RUN.jsonl ...]
import json, sys
def load(p): return {r['id']: r for r in map(json.loads, open(p))}
a = load(sys.argv[1])
for p in sys.argv[2:]:
    b = load(p)
    same_ids = a.keys() == b.keys()
    rec = sum(a[i]['record'] == b[i]['record'] for i in a if i in b)
    ans = sum(a[i]['proto'] == b[i]['proto'] and a[i]['base'] == b[i]['base'] for i in a if i in b)
    print('%s: records %d (same ids as the baseline: %s); same record digest %d; same stage answers %d; differ %d'
          % (p.rsplit('/', 1)[-1], len(b), same_ids, rec, ans, len(a) - ans))
    for k in ('replay', 'release_head', 'coherence', 'placed'):
        print('  %s true: %d' % (k, sum(bool(r['proto'].get(k)) for r in b.values())))
