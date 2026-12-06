# Round 2 check: the production record path (r2_full.c over every program, run_dw.py of the study) against the
# study's prototype tables. Writes corpus-426.txt. Titles, ids, families, offsets and digests only.
# usage: B2_CORPUS=... python3 -I compare.py R2_JSON STUDY_PROD_JSON STUDY_PROOF_JSON OUT_TXT
import sys, os, json
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'cdda-b2-study-2026-12-05'))
import corpus
C = corpus.load()
r2, prod, proof, out = sys.argv[1:5]
R = json.load(open(r2)); P = json.load(open(prod)); V = json.load(open(proof))
assert len(R) == 426 and all(R[i] is not None for i in R)
today = [i for i in R if P[i]['v0']['ok']]
for i in R:
    a, r = P[i]['v0'], R[i]
    assert r['rules']['ok'] == a['ok'] and (not a['ok'] or r['rules']['digest'] == a['digest']), i
    b = V[i]['v99']
    assert r['proof']['ok'] == b['ok'] and r['proof']['proof'] == b['proof'], i
    if b['ok']:
        for k in ('family', 'entries', 'digest', 'kind'): assert r['proof'][k] == b[k], (i, k)
    if a['ok']: assert not r['proof']['proof'] and r['proof']['digest'] == a['digest'], i
    if r['proof']['proof']: assert r['proof']['replay'] and not r['proof']['deferred'], i
through = sorted((i for i in R if R[i]['proof']['proof']), key=lambda i: (C[i]['group'], C[i]['title'], i))
lines = ['Round 2: the production record path over all 426 programs (read in place), K-UI\'s build',
         '(KUI_NATIVE_EXIT_RULES, rules 0x3f), then the same call with the data-word proof\'s bit.',
         'Compared with the study (docs/evidence/cdda-data-word-study-2026-12-06): prod.json variant 0 and',
         'proof.json variant 99 (MOVA counted, decision 1). compare.py asserts each line below.',
         '',
         'Programs read: %d' % len(R),
         'Records without the proof (today and round 1): %d, each the study\'s digest' % len(today),
         'The same %d with the proof\'s bit: the same digests, none through the proof' % len(today),
         'Records only through the proof: %d, each the study\'s family, entries, kind and digest;' % len(through),
         '  each replays as the reader replays it; none has the deferred start-up',
         'No other program resolved.',
         '',
         'Through the proof (group, product, region, title, family, kind, record digest):']
for i in through:
    g, r = C[i], R[i]['proof']
    lines.append('  %s  %-12s %-2s %-42s family %-2d kind %d  %s' % (g['group'], g['product'], g['region'],
                 g['title'][:42], r['family'], r['kind'], r['digest'][:16]))
open(out, 'w').write('\n'.join(lines) + '\n')
print('\n'.join(lines))
