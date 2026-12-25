#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Early SDK round 1, check 1: compare the four runs of check1.sh. Reads only the harness outputs, the study's
driver.json and landing.json, and old-decode.json. Prints ids, flags and counts.
usage: python3 -I check1_compare.py REPO OUT"""
import json, os, sys
repo, out = sys.argv[1:3]
run = {b: json.load(open(os.path.join(out, b + '.json'))) for b in ('base', 'off', 'nobit', 'on')}
st = os.path.join(repo, 'docs/evidence/cdda-early-sdk-2026-12-12/outputs')
drv = json.load(open(os.path.join(st, 'driver.json')))
land = json.load(open(os.path.join(st, 'landing.json')))
old = json.load(open(os.path.join(out, 'old-decode.json')))
games = {g['id']: g for g in json.load(open(os.path.join(repo, 'docs/evidence/cd-audio-corpus-2026-11-20/games.json')))}
# The spec's table, section 2: program, exit family, pool base and bytes K-UI proves.
SEVEN = {'1280': (7, 0x8C3661A0, 0xC99E60), '455': (7, 0x8C366420, 0xC99BE0), '1443': (7, 0x8C782A80, 0x87D580),
         '1444': (7, 0x8C782860, 0x87D7A0), '235': (10, 0x8C08BFE0, 0xF74020), '923': (7, 0x8CC00000, 0x400000),
         '927': (8, 0x8CC80000, 0x380000)}
ids = sorted(run['base'])
assert len(ids) == 426 and all(sorted(r) == ids for r in run.values())
for b in ('off', 'nobit'):
    same = sum(run[b][k]['gates'] == run['base'][k]['gates'] for k in ids)
    print('%-6s against base: %d of 426 rows equal (every field, record digest included)' % (b, same))
diff = [k for k in ids if run['on'][k]['gates'] != run['base'][k]['gates']]
print('on     against base: %d of 426 rows equal; %d differ' % (426 - len(diff), len(diff)))
pd109 = sorted(k for k, v in drv.items() if v.get('windows') and v['windows'][0]['after'] == ['904f', 'e500'])
print('pd 1.09 and 1.09a programs (driver.json): %d' % len(pd109))
def admitted(g):
    return bool(g.get('record')) and not (g.get('overlap') or g.get('small') or g.get('meets_stage'))
gain = [k for k in ids if admitted(run['on'][k]['gates']) and not admitted(run['base'][k]['gates'])]
print('gain an admitted record with the flag: %d' % len(gain))
for k in gain:
    g = run['on'][k]['gates']; o = old.get(k, {})
    want = SEVEN.get(k.split('-')[0])
    print('  %-36s pd109 %s, exit family %s, proof %s, replay %s, encode %s, placed %s, pool %08X + %X, as the spec '
          '%s; old decoder: family %s, family_valid %s, schema %s, decode %s' % (k[:36], k in pd109,
          g.get('exit_family'), g.get('proof'), g.get('replay'), g.get('encode'), g.get('placed'), g['pool'],
          g['pool_bytes'], want == (g.get('exit_family'), g['pool'], g['pool_bytes']), o.get('family'),
          o.get('family_valid'), o.get('schema'), o.get('decode')))
print('the gain is exactly the spec\'s seven: %s' % (sorted(k.split('-')[0] for k in gain) == sorted(SEVEN)))
others = [k for k in diff if k not in gain]
print('rows that differ and gain nothing: %d %s' % (len(others), others))
for k in others:
    a, b = run['base'][k]['gates'], run['on'][k]['gates']
    print('  %-36s record now %s, overlap %s, small %s, meets_stage %s, placed %s (before: record %s)' % (k[:36],
          b.get('record'), b.get('overlap'), b.get('small'), b.get('meets_stage'), b.get('placed'), a.get('record')))
print('old decoder over every written record: decode refused %d of %d; refused at schema() with the family '
      'check false: %d' % (sum(not o['decode'] for o in old.values()), len(old),
      sum(o['header'] and o['sealed'] and o['codec'] and not o['family_valid'] and not o['schema'] and not o['decode']
          for o in old.values())))
def study(k):
    L = land[k]
    if L['heap'] != 1 or not L['release'] or not L['call']: return 'E'
    kp = L['kui']
    if kp['overlap'] or kp['small'] or kp['meets_stage'] or not kp['placed']: return 'C'
    if not (L.get('exit_first') or L.get('exit_rules') or L.get('exit_proof')): return 'B'
    return 'A'
def now(g):
    if admitted(g): return 'A'
    if g['heap'] != 1 or not g['call'] or not g['release']: return 'E'
    if g.get('record'): return 'C'
    return 'B'
print('the other %d pd 1.09 programs: this run\'s refusal against landing.json\'s' % (len(pd109) - len(gain)))
count = {}
for k in pd109:
    if k in gain: continue
    a, b = now(run['on'][k]['gates']), study(k)
    count[a] = count.get(a, 0) + 1
    print('  %-36s now %s, landing %s%s' % (k[:36], a, b, '' if a == b else '  DIFFERS'))
print('counts now: %s' % ', '.join('%s %d' % (x, count.get(x, 0)) for x in 'ABCDE'))
