#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Early SDK round 1, check 3: early_family() over the 426 with and without KUI_NATIVE_SCI_EARLY_LOOP, against the
base's and the study's sci.json. Reads only sci_run's outputs and the study's records; prints ids and counts.
usage: python3 -I check3_compare.py REPO DIR (DIR holds sci_base.json, sci0.json, sci1.json, sci1-fixed.json,
sci1-second.json)"""
import json, os, sys
repo, d = sys.argv[1:3]
st = os.path.join(repo, 'docs/evidence/cdda-early-sdk-2026-12-12/outputs')
sci = json.load(open(os.path.join(st, 'sci.json')))
drv = json.load(open(os.path.join(st, 'driver.json')))
R = {b: json.load(open(os.path.join(d, 'sci%s.json' % b))) for b in ('_base', '0', '1', '1-fixed', '1-second')}
pd109 = sorted(k for k, v in drv.items() if v.get('windows') and v['windows'][0]['after'] == ['904f', 'e500'])
res = lambda b, k: R[b][k]['gates']['result']
def count(b, ks):
    c = {}
    for k in ks: c[res(b, k)] = c.get(res(b, k), 0) + 1
    return dict(sorted(c.items()))
ids = sorted(R['0'])
assert len(ids) == 426
print('base (823a004e): results %s' % count('_base', ids))
print('without the switch: results %s; equal to the base in %d of 426 (result and roles)' %
      (count('0', ids), sum(R['0'][k]['gates'] == dict(R['_base'][k]['gates']) for k in ids)))
# The study's sci.json: stubs 0 gives 0; one stub with the reviewed initializer, its parts true, gives 1.
def study(v):
    if not v['stubs']: return 0
    if v['stubs'] == 1 and v.get('reviewed_initializers') == 1 and v.get('common') and v.get('expevt') \
            and v.get('event_ok') and v.get('selected_is_common'): return 1
    return -1
agree = sum(study(sci[k]) == res('0', k) for k in ids)
print('without the switch against sci.json (stubs 0 -> 0; one stub, the reviewed initializer, parts true -> 1): '
      'agrees in %d of 426' % agree)
for k in ids:
    if study(sci[k]) != res('0', k): print('  differs: %s sci.json %s, run %s' % (k, study(sci[k]), res('0', k)))
loops = lambda k: sci[k]['shapes']['loop'] if isinstance(sci[k]['shapes']['loop'], list) else []  # 0 where no stub
loop = sorted(k for k in ids if len(loops(k)) == 1 and loops(k)[0]['default_ok'])
print('sci.json: one loop-shaped initializer with the reviewed default: %d programs; the pd 1.09 set: %s' %
      (len(loop), loop == pd109))
print('with the switch, the 31: results %s; one loop window each: %s; default handler as sci.json: %s' % (
      count('1', pd109), all(R['1'][k]['gates']['windows'] == 1 for k in pd109),
      all(R['1'][k]['gates'].get('original') == sci[k]['shapes']['loop'][0]['default'] and
          R['1'][k]['gates'].get('stub') == sci[k]['stub'] for k in pd109)))
rest = [k for k in ids if k not in pd109]
print('with the switch, the other %d: equal to without it in %d (result and roles)' % (
      len(rest), sum({x: y for x, y in R['1'][k]['gates'].items() if x not in ('loop', 'windows')} ==
                     {x: y for x, y in R['0'][k]['gates'].items() if x not in ('loop', 'windows')} for k in rest)))
print('  their loop windows found: %s' % count('1', [k for k in rest if R['1'][k]['gates']['windows']]))
for m in ('fixed', 'second'):
    b = '1-' + m
    applied = [k for k in pd109 if R[b][k]['gates']['applied']]
    print('refusal %-6s applied in %d of 31: results %s' % (m, len(applied), count(b, applied)))
