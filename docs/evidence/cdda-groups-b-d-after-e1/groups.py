#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""B/D after E1 study: K-UI's groups from bd_gates rows (the stops study's sort, with the 2.01 scan's heap counted
as found): A record and no pool rule; F no SCI family; E heap, start-up call or release; D driver or layout (rules
asked); C a record a pool rule refuses; B the rest (only the exit check fails).
usage: python3 -I groups.py GATES.json [V2_TRIAL.json]   (prints counts and ids only)"""
import json, sys, collections
def group(g):
    if g.get('record') and not (g.get('overlap') or g.get('small') or g.get('meets_stage')): return 'A'
    if g['sci'] != 1: return 'F'
    if g['heap'] != 1 or not g['call'] or not g['release']: return 'E'
    if g['driver'] != 1 or not g['rule_layout']: return 'D'
    if g.get('record'): return 'C'
    return 'B'
def soundtrack(row): return row['tracks'] == '4+'
if __name__ == '__main__':
    rows = json.load(open(sys.argv[1]))
    G = {k: group(r['gates']) for k, r in rows.items()}
    n = collections.Counter(G.values()); s = collections.Counter(G[k] for k in rows if soundtrack(rows[k]))
    print('groups: ' + ', '.join('%s %d (4+ %d)' % (x, n[x], s[x]) for x in 'ABCDEF'), '; total', sum(n.values()))
    if len(sys.argv) > 2:
        trial = json.load(open(sys.argv[2]))
        # the sizing study's trial rows carry the same gates in the older harness's names
        def tgroup(g):
            g = dict(g); g['heap'] = 1 if g.get('heap') == 1 or g.get('heap_family') else g.get('heap')
            return group(g)
        moved = collections.Counter()
        for k in sorted(rows):
            t = trial.get(k)
            if t is None: continue
            tg = tgroup(t['gates'] if 'gates' in t else t)
            if tg != G[k]: print('differs from the trial:', k, tg, G[k])
