#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study: what K-UI's builder still lacks for each program without a record, once round 1's rows are in.
The gates are the corpus harness's (docs/evidence/cdda-groups-b-d-after-e1/run_all.py), each worked out on its
own: extent, driver, SCI family, heap scan, slot, the start-up call's proof, layout (with the layout rules),
exits (with the exit rules and the data-word proof). A program can lack several.
usage: recount.py CORPUS_ROWS_ON_JSON ROWS_JSON BASE_JSONL [START_ORDER_JSONL]"""
import json, sys
from collections import Counter
d = json.load(open(sys.argv[1]))
kinds = {r['id']: r['kind'] for r in json.load(open(sys.argv[2]))}
base = {}
for l in open(sys.argv[3]):
    b = json.loads(l); base[b['id']] = b
def lacks(g):
    f = []
    if not g.get('extent_ok'): f.append('extent')
    if g.get('driver') != 1: f.append('driver')
    if g.get('sci') != 1: f.append('sci')
    if g.get('heap') != 1: f.append('heap scan (%s)' % g.get('heap'))
    elif not g.get('slot'): f.append('slot')
    if g.get('heap') == 1 and g.get('slot') and not g.get('call'): f.append('call')
    if not (g.get('layout') or g.get('rule_layout')): f.append('layout')
    if g.get('heap') == 1 and not any(g.get(x) for x in ('exit_first', 'exit_rules', 'exit_proof', 'exit_proof_rules')):
        f.append('exit')
    return f
rec = [k for k, v in d.items() if v['gates'].get('record')]
norec = [k for k in d if k not in set(rec)]
print('programs %d; with a record once round 1\'s rows are in: %d; without: %d' % (len(d), len(rec), len(norec)))
print('round 1\'s rows among the records: %s' % ', '.join(sorted(k.split('-')[0] for k in rec if kinds.get(k) == 'round-1')))
only = sorted(k for k in norec if lacks(d[k]['gates']) == ['call'])
print('without a record and lacking only the start-up call\'s proof: %d' % len(only))
for k in only:
    h = (base[k].get('hits') or [None])[0]; g = d[k]['gates']; note = ''
    if h:
        r4 = int(h['r4'], 16) & 0x1fffffff; r5 = int(h['r5'], 16); ref = []
        if r4 < 0x0c010000 + g['extent']: ref.append('over the program')
        if r5 // 4 < 0x47000 + 32: ref.append('quarter rule')
        if r4 < 0x0cf00000 and r4 + 0x47000 + 64 > 0x0ce00000: ref.append('meets the stage')
        note = 'model pool %s+%s; K-UI\'s pool refusals from it: %s' % (h['r4'], h['r5'], ', '.join(ref) or 'none')
    print('   %-50s %-36s tracks %-5s %s' % (k[:50], kinds.get(k, 'not one of the 21'), d[k].get('tracks'), note))
two = sorted(k for k in norec if kinds.get(k) and k not in only)
print('the 21\'s others without a record: %d' % len(two))
for k in two:
    print('   %-50s %-36s tracks %-5s lacks: %s' % (k[:50], kinds[k], d[k].get('tracks'), ', '.join(lacks(d[k]['gates']))))
more = [(k, d[k].get('tracks'), lacks(d[k]['gates'])) for k in norec]
more = [x for x in more if 'call' in x[2] and len(x[2]) > 1]
print('without a record and lacking the call\'s proof and at least one other gate: %d; by tracks: %s' % (
    len(more), ', '.join('%s %d' % (t, n) for t, n in sorted(Counter(t for _, t, _ in more).items()))))
c = Counter((t, ' + '.join(f)) for _, t, f in more)
for (t, f), n in sorted(c.items(), key=lambda x: (x[0][0], -x[1], x[0][1])):
    print('   tracks %-5s %3d  %s' % (t, n, f))
order = {}
if len(sys.argv) > 4:
    for l in open(sys.argv[4]):
        o = json.loads(l); order[o['id']] = o
print('of them, the programs with 4 or more tracks (the model\'s first start-up call; the stage\'s route result there):')
for k, t, f in sorted(more, key=lambda x: (' + '.join(x[2]), x[0])):
    if t != '4+': continue
    h = (base.get(k, {}).get('hits') or [None])[0]; o = order.get(k)
    print('   %-50s lacks: %-38s %s' % (k[:50], ' + '.join(f), ('call reached' + (', route %d' % o['route'] if o else '')) if h else 'call not reached'))
