#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check 5's answer: two OUTDIRs of routes_all.sh, before and after. Every line of every program must be the same text,
the stored record's key included. Cleopatra Fortune has no trial row before, so its answer before is the standard
reader's. After, its line on its own reader must be READY, and its line on the standard reader must keep its result.
The refusal text of the other pd 2.02 programs may change; none does unless it is printed here.
usage: routes_compare.py BEFORE AFTER"""
import collections
import json
import sys
from pathlib import Path
OURS = '156-T16603M-CLEOPATRA-FORTUNE'
PD202 = '107 125 423 439 480 647 648 649 658 659 665 731 875 881'.split()
a, b = ({(p.stem, json.loads(line)['id']): line for p in sorted(Path(d).glob('*.jsonl')) for line in p.open()}
        for d in sys.argv[1:3])
new = b.pop(('kit-pd202', OURS))
assert a.keys() == b.keys(), a.keys() ^ b.keys()


def counts(d, keep):
    return dict(collections.Counter(json.loads(d[k])['first']['result'] for k in d if keep(k)))


std = [k for k in a if k[0] == 'standard']
print(f'{len(std)} programs on the standard reader, {len(a) - len(std)} disc rows on their own readers; before and after')
for name, d in (('before', a), ('after', b)):
    print(f'{name}: standard reader {counts(d, lambda k: k[0] == "standard")}; own readers {counts(d, lambda k: k[0] != "standard")}')
moved = sorted(k for k in a if a[k] != b[k])
print(f'{len(moved)} answers differ in any field:', moved)
ok = set(moved) <= {('standard', OURS)}
for n in ('first', 'repeat'):
    x, y = (json.loads(d['standard', OURS])[n] for d in (a, b))
    print(f"Cleopatra Fortune on the standard reader, {n}: {x['result']} -> {y['result']}; fields that differ:",
          {k: (x.get(k), y.get(k)) for k in sorted(x.keys() | y.keys()) if x.get(k) != y.get(k)})
    ok &= x['result'] == y['result'] == 'UNSUPPORTED' and x['lines'] == y['lines']
new = json.loads(new)
for n, hit in (('first', False), ('repeat', True)):
    r = new[n]
    print(f"Cleopatra Fortune on its own reader, {n}: {r['result']}; record {r['record']}; taken from the card: {r['hit']}; {r['lines']}")
    ok &= r['result'] == 'READY' and r['hit'] == hit
seen = {i: json.loads(b[k])['first'] for i in PD202 for k in b if k[0] == 'standard' and k[1].startswith(i + '-')}
print(f'the other {len(seen)} pd 2.02 programs, after:', dict(collections.Counter(r['result'] for r in seen.values())))
ok &= len(seen) == 14 and all(r['result'] != 'READY' for r in seen.values())
print('PASS' if ok else 'FAIL')
sys.exit(not ok)
