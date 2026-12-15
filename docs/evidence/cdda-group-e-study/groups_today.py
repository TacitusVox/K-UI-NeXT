# SPDX-License-Identifier: GPL-3.0-only
# Group E study: K-UI's groups at 24e67e824a4c from ge_gates rows and the launch check's own answers (route_run),
# with the stops study's sort as the B/D study's groups.py has it: A a READY answer; F no SCI family; E heap,
# start-up call or release; D driver or layout; C a record a pool rule refuses; B the rest. Each id's group, its
# track class and the agreement of the harness's record with the launch check. Ids, counts and flags only.
# usage: python3 -I groups_today.py GATES.jsonl ROUTE.jsonl
import json, sys, collections
G = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[1])}
R = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[2])}
def group(g, r):
    if r['result'] == 'READY': return 'A'
    if g['sci'] != 1: return 'F'
    if not g['heap'] or not g['call'] or not g['release']: return 'E'
    if not g['layout']: return 'D'
    if g['record']: return 'C'
    return 'B'
agree = sum((G[i]['record']) == (R[i]['result'] not in ('UNSUPPORTED',)) for i in G)
print('harness record vs launch check (record or not):', agree, 'of', len(G))
for i in sorted(G):
    if G[i]['record'] != (R[i]['result'] != 'UNSUPPORTED'): print('  differs', i, R[i]['result'], R[i].get('log'))
n = collections.Counter(); s = collections.Counter(); grp = {}
for i in sorted(G):
    x = group(G[i], R[i]); grp[i] = x; n[x] += 1
    if G[i]['tracks'] == '4+': s[x] += 1
print('groups:', ', '.join('%s %d (4+ %d)' % (k, n[k], s[k]) for k in 'ABCDEF'), '; total', sum(n.values()))
for i in sorted(G, key=lambda k: (grp[k], k)):
    if grp[i] == 'E' and G[i]['tracks'] == '4+':
        g = G[i]
        print('E4+', i, 'heap', g['heap_plain'], g['heap_v201'], g['heap_v101'], 'call', g['call'], 'model', g['model_call'],
              'release', g['release'], 'layout', g['layout'], 'driver', g['driver'], g['driver_pd109'], g['driver_pd107'],
              'extent', g['extent_ok'], 'sci', g['sci'])
