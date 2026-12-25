#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check 5's answer: two OUTDIRs of routes_all.sh, before and after. Every line of every program must be the same text,
the stored record's key included. Yamazaki moves from kit D's file to reader Y's: its result and record are compared,
and its key, which also names the reader's rules, is shown.
usage: routes_compare_y.py BEFORE AFTER"""
import collections
import json
import sys
from pathlib import Path
YAMAZAKI = '473-HDR-0050-YAMAZAKI'
a, b = ({(p.stem.replace('kit-y', 'kit-d') if json.loads(line)['id'] == YAMAZAKI else p.stem, json.loads(line)['id']): line
         for p in sorted(Path(d).glob('*.jsonl')) for line in p.open()} for d in sys.argv[1:3])
assert a.keys() == b.keys()
std = [k for k in a if k[0] == 'standard']
print(f'{len(std)} programs on the standard reader, {len(a) - len(std)} disc rows on their own readers; before and after')
print('results on the standard reader:', dict(collections.Counter(json.loads(a[k])['first']['result'] for k in std)))
print('results on their own readers:', dict(collections.Counter(json.loads(b[k])['first']['result'] for k in b if k[0] != 'standard')))
moved = sorted(k for k in a if a[k] != b[k])
print(f'{len(moved)} answers differ in any field:', moved)
ok = moved in ([], [('kit-d', YAMAZAKI)])
x, y = (json.loads(d['kit-d', YAMAZAKI]) for d in (a, b))
for name in ('first', 'repeat'):
    print(f"Yamazaki, {name} launch: {x[name]['result']} -> {y[name]['result']}; record "
          f"{'the same' if x[name]['record'] == y[name]['record'] else 'DIFFERENT'} ({y[name]['record'][:16]}); "
          f"taken from the card: {x[name]['hit']} -> {y[name]['hit']}")
    ok &= x[name]['result'] == y[name]['result'] == 'READY' and x[name]['record'] == y[name]['record']
fields = sorted(k for n in ('first', 'repeat') for k in x[n] if x[n][k] != y[n][k])
print('fields that differ for Yamazaki:', fields, '; stored under', x['first']['stored_key'], '->', y['first']['stored_key'])
print('PASS' if ok else 'FAIL')
sys.exit(not ok)
