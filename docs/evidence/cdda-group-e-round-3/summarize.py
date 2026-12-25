# SPDX-License-Identifier: GPL-3.0-only
# Group E round 3 study: the recount of group E's 14 ("the pool and another check") on K-UI 0bc8f83d42a4 with its
# trial selector, from outputs/ (routed426.jsonl, gates426.jsonl, e14-*.jsonl), and the prototype reader V's
# answers against the standard reader's (prod-protoV-426.jsonl against prod-std-426.jsonl). Ids and answers only.
# usage: python3 -I summarize.py OUTPUTS
import collections, json, sys
O = sys.argv[1]
J = lambda f: {json.loads(l)['id']: json.loads(l) for l in open(O + '/' + f)}
R, G = J('routed426.jsonl'), J('gates426.jsonl')
E14 = ['962', '963', '964', '715', '1395', '1396', '1398', '663', '170', '457', '156', '1440', '007', '008']
by = {i.split('-')[0]: i for i in R}
print('K-UI 0bc8f83d42a4, routed (standard reader 78b9fec622e6; the 14 C-L trial rows on their kit readers):',
      dict(collections.Counter(r['result'] for r in R.values())))
print('\nGroup E, the pool and another check (14 soundtrack discs):')
for k in E14:
    i = by[k]; r = R[i]; g = G[i]
    print('  %-48s %-14s reader %-5s | %s' % (i, r['result'], r['reader'], '; '.join(x.replace('Native reader: ', '') for x in r['log'])))
    if r['result'] != 'READY':
        print('      gates: extent %s, driver %d (pd109 %d, pd107 %d), layout %s (%s), heap family %s, call %s (row %s), '
              'release %s, exits bare %s first %s rules %s proof %s proof+rules %s, record %s' % (
              g['extent_ok'], g['driver'], g['driver_pd109'], g['driver_pd107'], g['layout'], g['layout_via'],
              g['heap_family'], g['call'], g.get('call_row'), g['release'], g['exit_bare'], g.get('exit_first'),
              g.get('exit_rules'), g.get('exit_proof'), g.get('exit_proof_rules'), g['record']))
std, v = J('prod-std-426.jsonl'), J('prod-protoV-426.jsonl')
key = lambda r: (r['first']['result'], r['repeat']['result'], r['first']['lines'], r['repeat']['lines'])
d = [i for i in std if key(std[i]) != key(v[i])]
print('\nPrototype reader V (standard recipe + TOY_VIVA_START=1) on every program, against the standard reader:')
print('  READY', sum(r['first']['result'] == 'READY' for r in std.values()), '->', sum(r['first']['result'] == 'READY' for r in v.values()),
      '; programs whose answers or log lines differ:', len(d))
for i in d: print('   ', i, std[i]['first']['result'], '->', v[i]['first']['result'], v[i]['first']['lines'])
