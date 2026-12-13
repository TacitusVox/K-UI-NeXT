#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""CART diagnosis: the table of set.jsonl (run_set.py), one row a program, then the counts.
Columns: id; pd; model reached the call; words of the extent that differ from the file at the call; early_family()
on the file and on the live image; the handler both live templates name (plain or nesting); the route's answer on
the live image; the install routine's window (its SHA-256's first 12 hex) and its literal loads in the reviewed and
CART's shape; the nesting handler's fingerprint; the four live comparisons (copy, handler, default, ERI/RXI).
usage: tally.py SET_JSONL"""
import sys, json
from collections import Counter
rows = [json.loads(l) for l in open(sys.argv[1])]
c = Counter()
print('id | pd | reached | differing words | early file/live | live mode | route live | install window, reviewed/cart literals | nesting fp | copy,handler,default,eri/rxi')
for r in rows:
    if not r['reached']:
        print('%-44s | %s | no' % (r['id'][:44], r['pd'])); c['not reached', r['pd']] += 1; continue
    rt, nf, nl = r['route'], r['nesting_file'], r['nesting_live']
    mode = '-'
    if nl.get('early_family_file') == 1 or nf.get('early_family_file') == 1:
        t = nl.get('template_common_word_intevt')
        mode = 'plain' if t == nf.get('common') else 'nesting' if t == nf.get('nesting_place') else (t or '-')
    lc = rt.get('live_checks')
    live = '-' if not lc else ','.join(
        ('ok' if (x.get('differing_words', 0) == 0 and x.get('pass', True)) else 'FAIL') for x in lc)
    inst = '-' if 'install_window_sha256' not in nf else '%s %d/%d' % (
        nf['install_window_sha256'][:12], nf['reviewed_shape_literals'], nf['cart_shape_literals'])
    print('%-44s | %s | yes | %d | %s/%s | %s | %s | %s | %s | %s' % (
        r['id'][:44], r['pd'], rt['differing_words'], rt['early_family_file'], rt['early_family_live'], mode,
        rt['discover_live_image'], inst, nf.get('nesting_handler_fingerprint', '-'), live))
    c['reached', r['pd']] += 1
    c['image changed', r['pd']] += rt['differing_words'] > 0
    c['early file 1', r['pd']] += rt['early_family_file'] == 1
    if rt['early_family_file'] == 1:
        c['mode ' + mode, r['pd']] += 1
        c['route live %d' % rt['discover_live_image'], r['pd']] += 1
        c['install window ' + nf['install_window_sha256'][:12], r['pd']] += 1
        c['cart-shape literals 9', r['pd']] += nf['cart_shape_literals'] == 9
        c['nesting fp', r['pd']] += bool(nf['nesting_handler_fingerprint'])
        c['live checks all pass', r['pd']] += live == 'ok,ok,ok,ok'
print()
for k in sorted(c, key=lambda k: (k[1], k[0])):
    print('pd %-5s %-36s %d' % (k[1], k[0], c[k]))
