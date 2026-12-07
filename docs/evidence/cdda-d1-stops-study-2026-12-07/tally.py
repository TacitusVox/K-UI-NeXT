#!/usr/bin/env python3
"""Stops study (docs/cdda-d1-stops-study.md). usage: python3 -I tally.py REPO EVIDENCE_DIR
The study's tables from its outputs: groups as K-UI 945f4e0a836c sorts them (docs/evidence/cdda-d1-round/
corpus-on.json, rule layouts counted), the routine's second heap start (reinit.json), and the stop-then-start
restarts (restart2.json): with an unguarded heap call in the start (heap restart first, then the controller), or
the controller only. Hits that are a program's own start-up (boot_only) are listed apart."""
import sys, os, json, collections
repo, ev = sys.argv[1:3]
on = json.load(open(os.path.join(repo, 'docs/evidence/cdda-d1-round/corpus-on.json')))
st = json.load(open(os.path.join(ev, 'stops-summary.json')))
ri = json.load(open(os.path.join(ev, 'reinit.json')))
r2 = json.load(open(os.path.join(ev, 'restart2.json')))
def group(g):
    g = dict(g); g['layout'] = g['rule_layout']
    if g['record'] and not (g['overlap'] or g['small'] or g['meets_stage']): return 'A'
    if g['sci'] != 1: return 'F'
    if g['heap'] != 1 or not g['call'] or not g['release']: return 'E'
    if g['driver'] != 1 or not g['layout']: return 'D'
    if g['record']: return 'C'
    return 'B'
G = {k: group(on[k]['gates']) for k in st}
name = lambda k: '%s %s (%s)' % (st[k]['title'], st[k]['region'], st[k]['product'])
size = collections.Counter(G.values())
rows = collections.defaultdict(lambda: collections.defaultdict(list))
for k, r in ri.items():
    if r['hits'] and all(h['exact'] for h in r['hits']): rows[G[k]]['routine'].append(name(k))
for k, r in r2.items():
    if not r or not r['hits']: continue
    real = [h for h in r['hits'] if not h['boot_only']]
    if not real: rows[G[k]]['boot_only'].append(name(k)); continue
    heap = any('heap' in v for v in r['starts'].values())
    rows[G[k]]['heap_then_controller' if heap and not r['heap_guards'] else 'controller'].append(name(k))
kinds = ('routine', 'heap_then_controller', 'controller', 'boot_only')
print('group programs ' + ' '.join(kinds))
for g in 'ABCDEF':
    print('%s %d %s' % (g, size[g], ' '.join(str(len(rows[g][x])) for x in kinds)))
for g in 'ABCDEF':
    for x in kinds:
        for n in sorted(rows[g][x]): print('%s %s %s' % (g, x, n))
fc = collections.Counter(); fp = collections.Counter(); dr = collections.Counter()
for k, r in st.items():
    if r['addr'].get('driver') != 1: continue
    dr[G[k]] += 1
    if r['finish']: fp[G[k]] += 1
    if r['finish_calls']: fc[G[k]] += 1
print('driver found / finish found / finish called, by group:', ' '.join('%s %d/%d/%d' % (g, dr[g], fp[g], fc[g]) for g in 'ABCDEF'))
fam = collections.defaultdict(collections.Counter); famall = collections.defaultdict(collections.Counter)
for k, r in st.items():
    a = r['addr']
    if a.get('driver') != 1: continue
    famall[a.get('family')][G[k]] += 1
    if r['finish'] and a.get('consumer') and r['finish'][0] == a['consumer'] + 0xa2: fam[a.get('family')][G[k]] += 1
for f in sorted(famall, key=str):
    print('driver family %s: finish at consumer + 0xA2 / programs, by group:' % f, ' '.join('%s %d/%d' % (g, fam[f][g], famall[f][g]) for g in 'ABCDEF'))
