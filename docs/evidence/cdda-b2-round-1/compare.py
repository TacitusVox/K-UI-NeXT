#!/usr/bin/env python3
"""Round 1 check (B2): the production build against the study's recorded tables.
usage: python3 -I compare.py PROD_JSON STUDY_FULL_PATH_JSON STUDY_SINGLE_RULE_TXT OUT_TXT
  PROD_JSON  the study's run_proto.py with prod_rules.c as the binary
Compares, for all programs: today's records (rule set 0) with the study's `today`; all six rules with the study's
`rules` (rule c held as family 1 holds its loader, the owner's decision 2); and each rule's bit alone with all six.
Writes titles, counts, families and digests only."""
import sys, json, re
prod, study = json.load(open(sys.argv[1])), json.load(open(sys.argv[2]))
single = open(sys.argv[3]).read()
BIT = {12: 'r1', 13: 'r2', 14: 'r4', 15: 'r8', 16: 'r16', 17: 'r32'}
LETTER = {12: 'a', 13: 'b', 14: 'c', 15: 'd', 16: 'e', 17: 'f'}
L, bad = [], []
assert set(prod) == set(study), 'not the same programs'
unread = [i for i in prod if prod[i] is None]
today = [i for i in study if study[i]['today']['ok']]
same_today = [i for i in today if prod[i] and prod[i]['r0']['ok'] and prod[i]['r0']['digest'] == study[i]['today']['digest']]
extra_today = [i for i in study if not study[i]['today']['ok'] and prod[i] and prod[i]['r0']['ok']]
kept = [i for i in today if prod[i] and all(prod[i][k]['ok'] and prod[i][k]['digest'] == study[i]['today']['digest']
                                             for k in ('r1', 'r2', 'r4', 'r8', 'r16', 'r32', 'r63'))]
new_study = sorted(i for i in study if study[i]['rules']['ok'] and not study[i]['today']['ok'])
new_prod = sorted(i for i in prod if prod[i] and prod[i]['r63']['ok'] and not prod[i]['r0']['ok'])
L += ['Round 1, production build against the study (docs/evidence/cdda-b2-study-2026-12-05): %d programs, %d the harness could not read.' % (len(prod), len(unread)),
      '',
      "Today's records (no rule bit): %d of the study's %d with the same digest; programs with a record the study has none for: %d." % (len(same_today), len(today), len(extra_today)),
      "Those records under each rule's bit alone and under all six: unchanged for %d of %d." % (len(kept), len(today)),
      'New under all six: %d in the study, %d in the production build; the same programs: %s.' % (len(new_study), len(new_prod), 'yes' if new_study == new_prod else 'NO'),
      '']
if len(same_today) != len(today) or extra_today or len(kept) != len(today) or new_study != new_prod or unread:
    bad.append('totals')
for i in new_prod:
    p, s = prod[i]['r63'], study[i]['rules']
    fields = all(p[k] == s[k] for k in ('family', 'count', 'entries', 'thunk', 'kind', 'digest'))
    alone = [k for k in ('r1', 'r2', 'r4', 'r8', 'r16', 'r32') if prod[i][k]['ok']]
    own = alone == [BIT[p['family']]] and prod[i][alone[0]]['digest'] == p['digest'] and prod[i][alone[0]]['family'] == p['family']
    row = re.search(r'^rule %s family %2d .*%s\s*$' % (LETTER[p['family']], p['family'], re.escape(study[i]['product'])), single, re.M)
    ok = fields and own and p['replay'] and not p['deferred'] and row is not None
    if not ok: bad.append(i)
    L.append('rule %s family %2d entries %d kind %d  record as the study: %-3s  under its bit alone, same record: %-3s  replay: %-3s  %-34s %-3s %s' % (
        LETTER[p['family']], p['family'], p['count'], p['kind'], 'yes' if fields else 'NO', 'yes' if own else 'NO',
        'yes' if p['replay'] else 'NO', study[i]['title'][:34], study[i]['region'], study[i]['product']))
other = [i for i in prod if prod[i] and not prod[i]['r0']['ok'] and not prod[i]['r63']['ok'] and
         any(prod[i][k]['ok'] for k in ('r1', 'r2', 'r4', 'r8', 'r16', 'r32'))]
if other: bad.append('single')
L += ['', 'Programs that one rule alone resolves and all six do not: %d.' % len(other),
      'Rows or totals that do not hold: %d.' % len(bad)]
open(sys.argv[4], 'w').write('\n'.join(L) + '\n')
print('\n'.join(L))
sys.exit(1 if bad else 0)
