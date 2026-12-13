#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""CART diagnosis: the prototype against production on the model's memory at every program's start-up call
(all.jsonl: run_set.py with "all" and three more builds: the prototype with the stage's switch, production without
it, the prototype without it). Counts the route's answers and early_family()'s on the live image for each build and
lists every program whose answer differs between production and the prototype, with the switch on and off.
usage: compare.py ALL_JSONL"""
import sys, json
from collections import Counter
rows = [json.loads(l) for l in open(sys.argv[1])]
reached = [r for r in rows if r['reached']]
print('programs %d; the model reached the start-up call in %d' % (len(rows), len(reached)))
names = ['production, switch on', 'prototype, switch on', 'production, switch off', 'prototype, switch off']
for i, nm in enumerate(names):
    get = (lambda r: [r['route']['early_family_live'], r['route']['discover_live_image']]) if i == 0 else \
        (lambda r, i=i: r['alt'][i - 1])
    c = Counter(tuple(get(r)) for r in reached)
    print('%-24s (early_family live, route): %s' % (nm, ', '.join('%s: %d' % (k, c[k]) for k in sorted(c))))
on = [r for r in reached if [r['route']['early_family_live'], r['route']['discover_live_image']] != r['alt'][0]]
off = [r for r in reached if r['alt'][1] != r['alt'][2]]
print('switch on, production and prototype differ in %d: %s' % (len(on), ' '.join(
    '%s(%s->%s)' % (r['id'].split('-')[0], r['route']['discover_live_image'], r['alt'][0][1]) for r in on)))
print('switch off, production and prototype differ in %d' % len(off))
