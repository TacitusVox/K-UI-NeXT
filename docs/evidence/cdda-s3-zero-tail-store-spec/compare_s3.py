# SPDX-License-Identifier: GPL-3.0-only
"""S3 spec, step 0: s23_run.sh's two-launch runs on the 426 (spec 7).
  1. base vs S3: every program that is not a zero-tail row, every field of both launches equal (the key stored and
     the GMCACHE names asked included); a zero-tail row: the first launch equal apart from the five names asked
     more and the key stored, and the repeat launch a stored-record hit with no build, the first launch's record
     and lines, one name asked.
  2. S2 vs S2+S3: the same.
  3. The older K-UI with the newer card: the base tree's first launch on S3's card, and S2's on S2+S3's card, equal
     to that K-UI's own repeat launch (its own card) on every program, and no zero-tail record's name asked.
  4. S3 with its own card: the first launch equal to its own repeat launch on every program.
usage: compare_s3.py DIR... (two-base, two-s3, two-s2, two-s23, old-base-s3card, old-s2-s23card, s3-s3card .jsonl,
each taken from the first DIR that holds it)"""
import json, sys, os
def path(n): return next(p for p in (os.path.join(d, n + '.jsonl') for d in sys.argv[1:]) if os.path.exists(p))
load = lambda n: {r['id']: r for r in map(json.loads, open(path(n)))}
T = {n: load(n) for n in ('two-base', 'two-s3', 'two-s2', 'two-s23', 'old-base-s3card', 'old-s2-s23card', 's3-s3card')}
ids = sorted(T['two-base'])
assert all(sorted(t) == ids for t in T.values()) and len(ids) == 426
zt = [i for i in ids if any('reviewed zero tail' in l for l in T['two-base'][i]['first']['lines'])]
print('programs 426; zero-tail rows %d: %s' % (len(zt), ', '.join(i.split('-')[0] for i in zt)))
def pair(old, new, label):
    bad = []; keys = set()
    for i in ids:
        b, n = T[old][i], T[new][i]
        if i not in zt:
            for t in ('first', 'repeat'):
                if b[t] != n[t]: bad.append((i, t))
            continue
        bf, nf, nr = dict(b['first']), dict(n['first']), n['repeat']
        if nf['asked'] != bf['asked'] + 5: bad.append((i, 'asked'))
        k = nf.pop('stored_key', None); keys.add(k)
        if k is None or 'stored_key' in bf: bad.append((i, 'stored'))
        for f in ('asked', 'asked_digest'): bf.pop(f); nf.pop(f)
        if bf != nf: bad.append((i, 'first'))
        if not (nr['hit'] and nr['builds'] == 0 and nr['asked'] == 1 and nr['result'] == 'READY' and nr['record'] == nf['record']
                and nr['named'] == nf['named'] and nr['lines'] == nf['lines'] and 'stored_key' not in nr): bad.append((i, 'repeat'))
        print('  %s %-44s first: %s, record %s.., named %d of %d, %d names asked (base %d), stored under %s..; repeat: hit %s, builds %d, record %s, '
              'SHA-256 bytes %d (first %d), %d name asked'
              % (label, i, nf['result'], nf['record'][:8], nf['named'], b['bytes'], n['first']['asked'], b['first']['asked'], k[:8], nr['hit'],
                 nr['builds'], 'the same' if nr['record'] == nf['record'] else 'DIFFERS', nr['sha_bytes'], nf['sha_bytes'], nr['asked']))
    print('%s: programs not a zero-tail row equal in every field of both launches: %d of %d; zero-tail rows as stated: %d of %d; '
          'distinct keys stored %d; problems %d %s' % (label, len(ids) - len(zt) - len([x for x in bad if x[0] not in zt]),
          len(ids) - len(zt), len(zt) - len({x[0] for x in bad if x[0] in zt}), len(zt), len(keys), len(bad), bad[:4]))
print('== 1. base vs S3'); pair('two-base', 'two-s3', 'S3')
print('== 2. S2 vs S2+S3'); pair('two-s2', 'two-s23', 'S2+S3')
print('== 3. an older K-UI with the newer card')
for old, card, label in (('two-base', 'old-base-s3card', 'base K-UI with S3\'s card'), ('two-s2', 'old-s2-s23card', 'S2 K-UI with S2+S3\'s card')):
    bad = []; asked = 0; pre = 0
    for i in ids:
        own, c = dict(T[old][i]['repeat']), dict(T[card][i]['first'])
        pre += T[card][i]['preloaded'] > 0
        ap = c.pop('asked_preload'); own.pop('asked_preload')
        if own != c: bad.append(i)
        if i in zt and ap: asked += 1
    print('  %s: programs whose card held records %d; first launch equal to the K-UI\'s own repeat launch on %d of 426 %s; '
          'zero-tail rows whose stored record was asked for: %d of %d' % (label, pre, 426 - len(bad), bad[:4], asked, len(zt)))
    for i in zt:
        c = T[card][i]['first']
        print('    %-44s %s, record %s.., hit %s, builds %d, %d names asked, the zero-tail record asked: %s'
              % (i, c['result'], c['record'][:8], c['hit'], c['builds'], c['asked'], c['asked_preload']))
print('== 4. S3 with its own card')
bad = [i for i in ids if {k: v for k, v in T['s3-s3card'][i]['first'].items() if k != 'asked_preload'} !=
       {k: v for k, v in T['two-s3'][i]['repeat'].items() if k != 'asked_preload'}]
print('  first launch equal to two-s3\'s repeat launch on %d of 426 %s' % (426 - len(bad), bad[:4]))
