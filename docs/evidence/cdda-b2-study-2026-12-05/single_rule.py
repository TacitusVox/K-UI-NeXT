#!/usr/bin/env python3
# Study tool (B2): each candidate rule on alone, against all six at once.
# usage: B2_CORPUS=UNPACKED_DIR python3 -I single_rule.py FULL_SINGLE_JSON OUTDIR
#   FULL_SINGLE_JSON  run_proto.py with proto_full.c built -DB2_SINGLE (rule sets 0, each bit alone, 63 and 127)
# Writes single-rule.txt: titles, counts and digests, no program bytes.
import sys, os, json, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import corpus
X = corpus.load()
P = json.load(open(sys.argv[1]))
out = sys.argv[2]
SETS = (('r1', 'rule a alone'), ('r2', 'rule b alone'), ('r4', 'rule c alone, whole-body closure'),
        ('r68', "rule c alone, family 1's standard"), ('r8', 'rule d alone'), ('r32', 'rule e alone'),
        ('r16', 'rule f alone'), ('r63', 'all six, rule c with the closure'), ('r127', "all six, rule c with family 1's standard"))
LETTER = {1: 'a', 2: 'b', 4: 'c', 8: 'd', 32: 'e', 16: 'f'}
today = [i for i in X if P[i]['r0']['ok']]
L = ['Each rule of round 1 on alone, against all six at once: the whole record path on the host, all %d programs.' % len(X),
     'Rule sets are the harness mask bits (README). "new" is a program with no record today.', '']
for key, text in SETS:
    same = sum(P[i][key].get('digest') == P[i]['r0']['digest'] for i in today)
    new = [i for i in X if P[i][key]['ok'] and not P[i]['r0']['ok']]
    fam = ', '.join('family %d: %d' % kv for kv in sorted(collections.Counter(P[i][key]['family'] for i in new).items()))
    L.append('%-42s records of today unchanged %d of %d; new %2d (%s)' % (text + ':', same, len(today), len(new), fam or 'none'))
allsix = [i for i in X if P[i]['r127']['ok'] and not P[i]['r0']['ok']]
L += ['', 'The %d programs new under all six, one row each: the single rule sets that resolve it,' % len(allsix),
      "and whether each gives the record all six give (digest equal). The controller start-up's deferred form: %s." %
      ('none of them' if not any(P[i]['r127']['deferred'] for i in allsix) else 'SOME'), '']
bad = 0
for i in sorted(allsix, key=lambda i: (LETTER[P[i]['r127']['used']], X[i]['title'], X[i]['region'])):
    ref = P[i]['r127']
    alone = [k for k, _ in SETS[:7] if P[i][k]['ok']]
    equal = all(P[i][k]['digest'] == ref['digest'] and P[i][k]['family'] == ref['family'] for k in alone)
    six = 'also' if P[i]['r63']['ok'] and P[i]['r63']['digest'] == ref['digest'] else 'refused'
    expect = {'a': ['r1'], 'b': ['r2'], 'c': ['r4', 'r68'], 'd': ['r8'], 'e': ['r32'], 'f': ['r16']}[LETTER[ref['used']]]
    ok = equal and alone and set(alone) <= set(expect)
    bad += not ok
    L.append('rule %s family %2d  alone under: %-8s same record: %-3s  all six with the closure: %-7s  %-34s %-3s %s' % (
        LETTER[ref['used']], ref['family'], ','.join(k[1:] for k in alone), 'yes' if equal else 'NO', six,
        X[i]['title'][:34], X[i]['region'], X[i]['product']))
other = [i for i in X if not P[i]['r0']['ok'] and not P[i]['r127']['ok'] and any(P[i][k]['ok'] for k, _ in SETS)]
L += ['', 'Programs that a single rule set resolves and all six do not: %d.' % len(other),
      'Rows above that do not hold (a second rule set, or another record): %d.' % bad]
open(os.path.join(out, 'single-rule.txt'), 'w').write('\n'.join(L) + '\n')
print('\n'.join(L))
