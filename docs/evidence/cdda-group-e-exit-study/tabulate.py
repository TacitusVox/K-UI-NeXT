# SPDX-License-Identifier: GPL-3.0-only
# Group E exit study: over the 426, the programs no bare pass admits (plain, rules, proof, proof with rules), grouped
# by where the proof-with-rules pass refuses (exit_discover's line, a census refusal and its value); and the rows a
# second run changes (the prototype). Ids and numbers only.
# usage: python3 -I tabulate.py ALL.jsonl [OTHER.jsonl]
import collections, json, sys
rows = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[1])}
bare = ['bare', 'rules_bare', 'proof_bare', 'proof_rules_bare']
groups = collections.defaultdict(list); passed = 0
for i, r in sorted(rows.items()):
    if any(r[k]['ok'] for k in bare): passed += 1; continue
    b = r['proof_rules_bare']
    groups[(b.get('line'), b.get('census_value', '')[:8], 'interior' in b)].append(i.split('-')[0])
print('programs %d; a bare pass admits the exits of %d' % (len(rows), passed))
for k, v in sorted(groups.items(), key=lambda kv: -len(kv[1])):
    print('%3d  refused at exit line %s%s%s: %s' % (len(v), k[0], ', census load of ' + k[1] if k[1] else '',
          ', interior' if k[2] else '', ' '.join(v)))
if len(sys.argv) > 2:
    other = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[2])}
    changed = [i for i in rows if rows[i] != other[i]]
    print('rows changed by the second run: %d' % len(changed))
    for i in changed:
        print('  %s: %s' % (i, {k: (rows[i][k]['ok'], other[i][k]['ok'], other[i][k].get('family'))
                                 for k in bare if rows[i][k] != other[i][k]}))
