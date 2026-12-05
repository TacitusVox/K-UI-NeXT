#!/usr/bin/env python3
# Study tool (B2): rule d asks the firmware-check question beside one loader. What does it answer beside each
# loader, and may a negative answer refuse?
# usage: B2_CORPUS=UNPACKED_DIR python3 -I rule_d_question.py PROTOSINGLE_BINARY FULL_SINGLE_JSON OUTDIR
# Writes rule-d-question.txt: titles, counts and answers, no program bytes.
import sys, os, json, subprocess, collections
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import corpus
X = corpus.load()
exe, base, out = sys.argv[1], json.load(open(sys.argv[2])), sys.argv[3]
LOADER = {1: 'ordinary', 2: 'PVR', 3: 'compact'}
def run(i, env):
    e = dict(os.environ); e.update(env)
    r = subprocess.run([exe, X[i]['path']], capture_output=True, text=True, env=e)
    return json.loads(r.stdout), sorted(set(r.stderr.split('\n')) - {''})
def many(env):
    with ThreadPoolExecutor(8) as ex: return dict(zip(sorted(X), ex.map(lambda i: run(i, env), sorted(X))))
said = many({'B2_SAY': '1'})
L = ["Rule d's question (the firmware check beside one loader), asked by the prototype beside any one loader.",
     'Answers: 1 the firmware check is there, 0 it is not, -1 the census does not hold with it.', '',
     'Asked in %d of %d programs; answers by loader kind:' % (sum(1 for i in X if said[i][1]), len(X))]
count = collections.Counter()
for i in X:
    for line in said[i][1]:
        family, answer = line.split()
        count[(LOADER.get(int(family), family), int(answer))] += 1
for (loader, answer), n in sorted(count.items()): L.append('  %-8s loader, answer %2d: %d' % (loader, answer, n))
new = [i for i in X if base[i]['r127']['ok'] and not base[i]['r0']['ok']]
L += ['', 'The 14 newly resolved programs:']
for i in sorted(new, key=lambda i: (X[i]['title'], X[i]['region'])):
    L.append('  %-34s %-3s %s' % (X[i]['title'][:34], X[i]['region'], '; '.join(
        '%s loader, answer %s' % (LOADER.get(int(l.split()[0]), l.split()[0]), l.split()[1]) for l in said[i][1]) or "not asked (no loader, or the early pair's flow)"))
L.append('')
for text, env in (('a negative answer beside ANY one loader refuses', {'B2_NEG_ANY': '1'}),
                  ('a negative answer beside the COMPACT loader refuses (the spec)', {'B2_NEG_COMPACT': '1'})):
    got = many(env); changed = []
    for i in sorted(X):
        for k in base[i]:
            if not k.startswith('r'): continue
            if (got[i][0][k]['ok'], got[i][0][k].get('digest')) != (base[i][k]['ok'], base[i][k].get('digest')):
                changed.append('%s %s' % (X[i]['title'], X[i]['region'])); break
    L.append('If %s: %d of %d programs change their answer%s' % (text, len(changed), len(X), (': ' + ', '.join(changed)) if changed else ''))
open(os.path.join(out, 'rule-d-question.txt'), 'w').write('\n'.join(L) + '\n')
print('\n'.join(L))
