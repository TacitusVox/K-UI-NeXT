# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1b study: the family 2 programs with a P2 store into their lock cell (the diagnosis's
# normalizers.jsonl and startform.jsonl), joined with this study's driver censuses (base, form 2) and K-UI's CD music
# route rows (base, form 2). Prints, per program: the store's form, the driver family before and after, the route
# result before and after, and the counts. Ids, families and results only.
# usage: python3 -I p2join.py NORMALIZERS STARTFORM DRIVERS_BASE DRIVERS_F2 ROWS_BASE ROWS_F2
import json, sys, collections
norm = {r['id']: r for r in (json.loads(l) for l in open(sys.argv[1]))}
forms = {r['id']: r for r in (json.loads(l) for l in open(sys.argv[2])) if 'id' in r}
def drivers(p):
    out = {}
    for l in open(p):
        r = json.loads(l); out[r['path'].split('/')[1]] = r
    return out
db, df = drivers(sys.argv[3]), drivers(sys.argv[4])
rb = {r['id']: r for r in (json.loads(l) for l in open(sys.argv[5]))}
rf = {r['id']: r for r in (json.loads(l) for l in open(sys.argv[6]))}
p2 = sorted(i for i, r in norm.items() if r.get('family') == 2 and r.get('normalizer_stores'))
c = collections.Counter()
for i in p2:
    f = ','.join(sorted(set(x['form'] for x in forms.get(i, {}).get('forms', [])))) or '?'
    a, b = db[i].get('family', db[i].get('discovery')), df[i].get('family', 'refused %s' % df[i].get('discovery'))
    print('%-48s form %-10s family %s -> %s; route %s -> %s%s' % (i, f, a, b, rb[i]['result'], rf[i]['result'],
          ' (stored)' if rf[i].get('stored') else ''))
    c[(f, str(b), rf[i]['result'])] += 1
print('programs', len(p2))
for k, v in sorted(c.items()): print(' ', k, v)
