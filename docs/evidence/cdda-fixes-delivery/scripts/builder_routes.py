# SPDX-License-Identifier: GPL-3.0-only
"""The build folders' own trial_routes.py runs, one line per script. usage: builder_routes.py NAME=trial-route.jsonl..."""
import json
import sys
from collections import Counter


def refusals(v, name=''):
    if isinstance(v, dict):
        for k, x in v.items(): yield from refusals(x, f'{name}.{k}' if name else k)
    elif isinstance(v, list):
        for x in v: yield from refusals(x, name)
    elif 'refusal' in name and not name.startswith('B'): yield name, v


for a in sys.argv[1:]:
    n, f = a.split('=', 1); R = [json.loads(l) for l in open(f)]; T = [r for r in R if 'B_override_prepared' in r]
    print(f'== {n}: {len(R)} lines, {len(T)} rows of the table; staged with the right file:',
          sum(bool(r['B_override_prepared'] and r['B_staged'] and not r['B_refusal'] and not r['B_staged_changes']) for r in T))
    print('  files staged:', dict(Counter(f"{r['kit']} {r['B_staged']['build']}" for r in T if r['B_staged'])))
    for (k, t), c in sorted(Counter(x for r in T for x in refusals(r)).items(), key=str): print(f'  {k} x{c}: {t}')
    for r in R:
        if r not in T: print('  other line:', {k: v for k, v in r.items() if 'path' not in k})
