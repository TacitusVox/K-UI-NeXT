#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""pd 1.07 round 2, checks 2, 2b and 2c: compare check2.sh's outputs. Prints ids and answers only.
usage: check2_compare.py OUT SCI107.json CART_STATIC_ALL_NEW.txt"""
import json, sys
from collections import Counter
O, SCI, STATIC = sys.argv[1:4]
TEN = {'1107', '1315', '502', '583', '753', '868', '869', '870', '940', '941'}
num = lambda i: i.split('-')[0]
ok = True
def say(cond, text):
    global ok
    ok &= bool(cond); print('%s %s' % ('PASS' if cond else 'FAIL', text))
def rows(name):
    return {l.split('\t')[0]: json.loads(l.rstrip('\n').split('\t')[1]) for l in open('%s/sci-%s.tsv' % (O, name))}
base, loop, unrolled = rows('base'), rows('loop'), rows('unrolled')
say(len(base) == len(loop) == len(unrolled) == 426, '2: 426 programs in each build')
print('   base (8f3c7cac, loop on): %s' % dict(sorted(Counter(r['early_family'] for r in base.values()).items())))
d = [i for i in base if base[i] != loop[i]]
say(not d, '2: this tree, loop on, unrolled off: equal to the base in 426 of 426 (%d differ)' % len(d))
d = {num(i) for i in base if base[i] != unrolled[i]}
say(d == TEN, '2: unrolled on: differs from the base in exactly the ten: %s' % ' '.join(sorted(d, key=int)))
for i in sorted((i for i in base if num(i) in TEN), key=lambda x: int(num(x))):
    a, b = base[i], unrolled[i]
    say(b['early_family'] == 1 and b['selected_is'] == 'plain',
        '2: %-48s base %d, unrolled %d with the %s handler' % (i, a['early_family'], b['early_family'], b.get('selected_is')))
print('   unrolled on: %s' % dict(sorted(Counter(r['early_family'] for r in unrolled.values()).items())))
sci = json.load(open(SCI))
s870 = sci['870-T17001M-PENPEN-TRIICELON']
say(s870.get('expevt') is False and unrolled['870-T17001M-PENPEN-TRIICELON']['early_family'] == 1,
    "2: 870's EXPEVT stub is not the reviewed one in sci107.json (%s), and it gains its initializer" % s870.get('expevt_differs_at'))
ten_sci = all(sci[i].get('stubs') == 1 and sci[i].get('selected_is_common') and not sci[i].get('reviewed_initializers')
              and not sci[i].get('loop_initializers') for i in base if num(i) in TEN)
say(ten_sci, '2: in sci107.json the ten have one stub, the plain handler selected, no reviewed or loop initializer')
# The CART round's static counts, with both switches.
new = [l.rstrip() for l in open(O + '/static-all-unrolled.txt')]
old = [l.rstrip() for l in open(STATIC)]
def counts(lines):
    out = {}
    for l in lines:
        parts = l.rsplit(None, 1)
        if len(parts) == 2 and parts[1].isdigit() and ':' not in parts[0]:
            out[parts[0].rstrip()] = int(parts[1])
    return out
cn, co = counts(new), counts(old)
for k in sorted(set(cn) | set(co)):
    print('   %-100s CART round %5s, now %5s' % (k, co.get(k, '-'), cn.get(k, '-')))
kept = all(cn.get(k) == v for k, v in co.items() if k.startswith('early_family 1') or k == 'programs')
say(kept, '2: the CART round\'s early_family 1 rows (129 reviewed, 31 loop with syInt 1.05\'s routine) unchanged')
added = sum(v for k, v in cn.items() if k.startswith('early_family 1') and k not in co)
say(added == 10, '2: one new early_family 1 row with the ten (%d)' % added)
# 2b.
for l in open(O + '/nest-run.tsv'):
    gid, nest, top, j = l.rstrip('\n').split('\t'); r = json.loads(j)
    say(r.get('applied') and r['early_family'] == 1 and r['selected_is'] == 'nesting' and r['nesting'] == nest.lower(),
        '2b: %-48s stores applied (handler %s, stack top %s): early_family %s, %s handler selected' % (
            gid, nest, top, r['early_family'], r.get('selected_is')))
# 2c.
for l in open(O + '/check2c.txt'):
    say('equal' in l and 'DIFFERS' not in l, l.strip())
print('ALL PASS' if ok else 'SOME FAIL')
