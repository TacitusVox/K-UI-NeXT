# Study tool (data-word proof): writes proof.txt, proof.json, audit.txt and windows.txt from the harness runs.
# usage: B2_CORPUS=... python3 -I tables.py PROD_JSON PROOF_JSON AUDIT_DIR WINDOW_BINARY OUTDIR
#   PROD_JSON   run_dw.py over the production scanner (variant 0)
#   PROOF_JSON  run_dw.py over the prototype with variants 97 (the proof) and 99 (the proof, MOVA counted)
#   AUDIT_DIR   run_audit.py outputs audit-rules.json, audit-mova.json, audit-any-halfword.json, audit-calls.json
import sys, os, json, re, subprocess
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'cdda-b2-study-2026-12-05'))
import corpus
C = corpus.load()
prod, proof, adir, window, out = sys.argv[1:6]
P = json.load(open(prod)); V = json.load(open(proof))
FAM = {1: 'family 1', 2: 'family 2', 3: 'family 3', 4: 'family 4', 5: 'family 5', 7: 'family 7', 9: 'family 9',
       10: 'family 10', 13: 'family 13 (rule b)', 14: 'family 14 (rule c)'}
for i in V:
    for v in ('v97', 'v99'):
        assert V[i][v]['ok'] == P[i]['v0']['ok'] or V[i][v]['proof'], i
        if P[i]['v0']['ok']: assert not V[i][v]['proof'] and V[i][v]['digest'] == P[i]['v0']['digest'], i
today = sum(P[i]['v0']['ok'] for i in P)
rows = []; js = {}
for i in sorted(V, key=lambda i: (C[i]['group'], C[i]['title'], i)):
    a, b = V[i]['v97'], V[i]['v99']
    if not (a['calls'] or b['calls']): continue
    g = C[i]
    def state(r):
        if not r['ok']: return 'refused'
        return ('offered' if not r['small'] and not r['overlap'] else
                'resolved; refused by the pool rule (%s)' % ('the pool overlaps the program' if r['overlap'] else 'pool too small'))
    rows.append('%s  %-12s %-2s %-40s %-42s %s' % (g['group'], g['product'], g['region'], g['title'][:40],
        ('%s, %s' % (FAM.get(a['family'], 'family %d' % a['family']), state(a))) if a['ok'] else 'refused',
        ('same' if b['ok'] == a['ok'] and (not a['ok'] or b['digest'] == a['digest']) else
         ('%s, %s' % (FAM.get(b['family'], 'family %d' % b['family']), state(b))) if b['ok'] else 'refused')))
    js[i] = {'group': g['group'], 'product': g['product'], 'region': g['region'], 'title': g['title'],
             'proof': {k: a[k] for k in a if k in ('ok', 'family', 'count', 'entries', 'kind', 'replay', 'digest', 'deferred',
                                                     'overlap', 'small', 'windows', 'calls', 'scans', 'max_bytes')},
             'proof_mova': {k: b[k] for k in b if k in ('ok', 'family', 'count', 'entries', 'kind', 'replay', 'digest', 'deferred',
                                                          'overlap', 'small', 'windows', 'calls', 'scans', 'max_bytes')}}
def count(v, f): return sum(1 for i in V if V[i][v]['proof'] and f(V[i][v]))
lines = ['The data-word proof on the whole record path, all 426 programs (dw_full.c over the production code of K-UI',
         'f178e0bc09d5\'s record path, with round 1\'s six rules; the proof runs only where that path refuses).',
         'Column "proof": the proof as specified (variant 97). Column "MOVA": the same with a MOVA read counted (variant 99).',
         'offered: K-UI\'s two pool rules for the CD music reader\'s 284 KiB lease pass. Every record replays as the reader replays',
         'it, with no proof code (replay true for all), and none has the deferred controller start-up.', '',
         'Programs that give a record today: %d. With the proof: the same %d, each with the same record digest.' % (today, today),
         'Newly resolved: %d (%d offered); with MOVA counted: %d (%d offered).' % (
             count('v97', lambda r: 1), count('v97', lambda r: not r['small'] and not r['overlap']),
             count('v99', lambda r: 1), count('v99', lambda r: not r['small'] and not r['overlap'])),
         'Programs where the proof was tried: %d; at most %d islands in one program, each one more pass over the program.' % (
             sum(1 for i in V if V[i]['v99']['calls']), max(V[i]['v99']['calls'] for i in V)),
         '', 'grp product      rg title                                    proof                                      MOVA'] + rows
open(os.path.join(out, 'proof.txt'), 'w').write('\n'.join(lines) + '\n')
json.dump(js, open(os.path.join(out, 'proof.json'), 'w'), indent=1, sort_keys=True)
A = {k: json.load(open(os.path.join(adir, 'audit-%s.json' % k))) for k in ('rules', 'mova', 'any-halfword', 'calls')}
def summary(k):
    R = A[k]
    return '%-13s islands standing %9d of %9d; programs with an overlap %3d; halfwords in both %d' % (k,
        sum(r['alive'] for r in R.values()), sum(r['candidates'] for r in R.values()),
        sum(1 for r in R.values() if r['overlap']), sum(r['overlap'] for r in R.values()))
R = A['rules']
alines = ['The independent check (dw_audit.c) on all 426 programs, each to the extent the record path uses.',
          'Islands: every island the rules can form (from RTS, BRA, JMP, BRAF and RTE alike), and the largest set of them',
          'that satisfies the rules together. Every proof the scanner can establish lies inside that set.',
          'Code: a recursive-descent walk from the program\'s entry (fall-through, direct branches and calls, calls and jumps',
          'through a register loaded from a literal, and literal-loaded addresses that start with a usual prologue).',
          'An overlap is a halfword in a standing island that the walk reaches as code.', '',
          'Halfwords walked as code: %d of %d (the walk does not follow tables of addresses; the rest is data or code it' % (
              sum(r['reached_halfwords'] for r in R.values()), sum(r['bytes'] // 2 for r in R.values())),
          'does not reach). Halfwords inside standing islands: %d.' % sum(r['dead_halfwords'] for r in R.values()), '',
          summary('rules') + '   (the proof\'s rules)',
          summary('mova') + '   (the same, a MOVA read counted)',
          summary('any-halfword') + '   (check of the check: any halfword may open an island)',
          summary('calls') + '   (check of the check: a BSR or JSR may open an island)']
open(os.path.join(out, 'audit.txt'), 'w').write('\n'.join(alines) + '\n')
txt = open(os.path.join(HERE, '..', 'cdda-b2-study-2026-12-05', 'scanner-sources.txt')).read().split('\n\n')[1:]
wl = ['The interior scanner alone on the window the B2 study found refused (scanner-sources.txt), without and with the',
      'proof (dw_window.c). Variant 97: the proof as specified; 99: with a MOVA read counted.', '']
for blk in txt:
    ls = blk.strip().split('\n'); m = re.match(r'(.*?) \((.*) at (\d+), (\d+) bytes\)', ls[0]); name = m.group(1)
    g = [g for g in C.values() if g['group'] == 'B' and g['product'].replace(' ', '') in name.replace(' ', '') and g['title'].split()[0] in name][0]
    r = [json.loads(subprocess.check_output([window, g['path'], v, m.group(3), m.group(4)], text=True)) for v in ('97', '99')]
    assert not r[0]['without'] and not r[1]['without']
    wl.append('%-46s %-22s at %8s: today refused; proof %s; MOVA %s' % (name[:46], m.group(2), m.group(3),
              'passes' if r[0]['with'] else 'refuses', 'passes' if r[1]['with'] else 'refuses'))
open(os.path.join(out, 'windows.txt'), 'w').write('\n'.join(wl) + '\n')
print('written')
