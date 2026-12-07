#!/usr/bin/env python3
"""Round D-1 host checks 1 to 4, summarized from the harness outputs in this folder.
usage: python3 -I summarize.py EVIDENCE_DIR > checks.txt"""
import json, sys, os
E = sys.argv[1]
today = json.load(open(os.path.join(E, '../cdda-c-d-study-2026-12-07/today.json')))
off = json.load(open(os.path.join(E, 'corpus-off.json')))
on = json.load(open(os.path.join(E, 'corpus-on.json')))
checks = json.load(open(os.path.join(E, 'checks.json')))
name = {0: '-', 1: 'D2', 2: 'D1'}
def label(r): return '%-2s %-12s %s' % (r['region'], r['product'], r['title'][:34])
old = set().union(*(set(r['gates']) for r in today.values() if r['gates']))
print('Host check 1: the record path over all %d programs (d1_gates.c), K-UI\'s switch off and on.' % len(on))
same = sum(1 for k in today if {f: v for f, v in off[k]['gates'].items() if f in old} == today[k]['gates'])
print('  off (build_proof, today\'s call): %d of %d rows equal the study\'s today.json field for field' % (same, len(today)))
for side, rows in (('off', off), ('on', on)):
    rec = [k for k in rows if rows[k]['gates']['record']]
    bad = [k for k in rec if not (rows[k]['gates']['replay'] and rows[k]['gates']['encode'])]
    print('  %-3s records %d; each replayed by the reader\'s replay and encoded again to the same wire: %d failures'
          % (side, len(rec), len(bad)))
changed = []
for k in sorted(on):
    a, b = off[k]['gates'], on[k]['gates']
    diff = [f for f in b if f not in ('rule_layout', 'rule_layout_rule') and a.get(f) != b[f]]
    if diff or b['rule_layout'] != a['layout']: changed.append(k)
unchanged_digest = sum(1 for k in on if k not in changed and on[k]['gates'].get('digest') == off[k]['gates'].get('digest'))
print('  rows outside the rules\' rows: %d, every field the same, record digest included (%d with a record)'
      % (len(on) - len(changed), sum(1 for k in on if k not in changed and on[k]['gates']['record'])))
print('  rows the rules change: %d' % len(changed))
for k in changed:
    g = on[k]['gates']
    print('    %s  rule %s  record %-5s %s' % (label(on[k]), name[g['rule_layout_rule']], g['record'],
          ('exit family %d, placed %s, digest %s' % (g['exit_family'], g['placed'], g['digest'][:16])) if g['record']
          else 'layout only'))
print()
print('Host check 2: the reader\'s binding (d1_checks.c bind): the root\'s transport on the SH model, then')
print('kui_vmu_native_layout_bind_checked with the lease at the record pool\'s bottom.')
for k, c in sorted(checks.items()):
    if 'bind' in c:
        b = c['bind']
        print('    %s  rule %s  model calls %d  bound %s  slots %s  diagnostic %s' % (label(c), name[b['layout_rule']],
              b['model_calls'], b['bound'], b['slots'], b['diag'][0]))
print()
print('Host check 3: the stage\'s own discovery as the reader builds it (d1_stage.c, KUI_ON_CONSOLE, no switch).')
for k, c in sorted(checks.items()):
    print('    %s  driver %d  stage layout %s' % (label(c), c['stage']['driver'], c['stage']['stage_layout']))
print()
print('Host check 4: whole-proof mutations on the owner\'s programs (d1_checks.c mutate), each alone; refused means')
print('no layout with the rules asked for and no record. The second root has a control at the same place.')
for k, c in sorted(checks.items()):
    m = c['mutate']
    sr = m['mutations'][-1]
    print('    %s  rule %s  refused %d of %d  (second root at %s, %s)' % (label(c), name[m['layout_rule']],
          m['refused'], m['of'], sr['at'], 'after the program' if sr['after_program'] else 'inside it'))
kinds = {}
for c in checks.values():
    for x in c['mutate']['mutations']:
        kinds.setdefault((name[c['mutate']['layout_rule']], x['what']), [0, 0])
        kinds[(name[c['mutate']['layout_rule']], x['what'])][0] += (not x['layout'] and not x['record'])
        kinds[(name[c['mutate']['layout_rule']], x['what'])][1] += 1
for (r, w), (ok, n) in sorted(kinds.items()):
    print('    %s  %-42s refused on %d of %d programs' % (r, w, ok, n))
