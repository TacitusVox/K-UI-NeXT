# SPDX-License-Identifier: GPL-3.0-only
# Group E study: ge_gates on the corpus programs, read in place, with the start-up model's first call (the F-1
# study's model-base.jsonl) as the stand-in for an unproved call. Ids, flags and addresses only.
# usage: B2_CORPUS=... python3 -I run_gates.py GE_GATES RULE_BITS LEASE OUT.jsonl [ID...]
import json, os, subprocess, sys
H = os.path.dirname(os.path.abspath(__file__)); EV = os.path.dirname(H)
sys.path.insert(0, os.path.join(EV, 'cdda-b2-study-2026-12-05')); import corpus
gates, bits, lease, out = sys.argv[1:5]; want = set(sys.argv[5:])
model = {}
for l in open(os.path.join(EV, 'cdda-f1-study-2026-12-11', 'model-base.jsonl')):
    r = json.loads(l)
    if r.get('hits'): model[r['id']] = r['hits'][0]
c = corpus.load()
with open(out, 'w') as f:
    for i in sorted(c):
        if want and i.split('-')[0] not in want: continue
        args = [gates, c[i]['path'], bits, lease]
        m = model.get(i)
        if m and not (m['m4'] or m['m5'] or m['mpr'] or m['msp']): args += [m['r4'], m['r5'], m['pr'], m['sp']]
        row = json.loads(subprocess.run(args, capture_output=True, text=True, check=True).stdout)
        row['id'] = i; row['tracks'] = c[i]['tracks']; row['title'] = c[i]['title']; row['region'] = c[i]['region']
        row['product'] = c[i]['product']; row['model_reached'] = m is not None
        f.write(json.dumps(row, sort_keys=True) + '\n')
