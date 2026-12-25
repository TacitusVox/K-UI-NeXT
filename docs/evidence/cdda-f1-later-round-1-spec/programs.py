# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds, round 1 spec 3.1: the 14 soundtrack-disc programs of the step and the round's two controls:
size, CRC-32 and SHA-256 of 1ST_READ.BIN (read in place), and K-UI's launch-check answer and log in each given
route426 output (today's first). Hashes, sizes and answers only.
usage: B2_CORPUS=... programs.py ROUTE.jsonl..."""
import hashlib, json, os, sys, zlib
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'cdda-b2-study-2026-12-05'))
import corpus
IDS = [('1399', 'zero tail, top stack (round 1)'), ('1400', 'zero tail, top stack (round 1)'),
       ('1232', 'zero tail, top stack (round 1)'), ('1233', 'zero tail, top stack (round 1)'),
       ('1284', 'late route bind'), ('1285', 'late route bind'), ('206', 'late route bind'), ('207', 'late route bind'),
       ('425', 'late route bind'), ('1018', 'restart row'), ('1019', 'restart row'), ('1017', 'restart row'),
       ('1173', 'restart row'), ('1216', 'restart row'), ('1077', 'control C1'), ('859', 'control C2')]
c = corpus.load()
runs = [{json.loads(l)['id']: json.loads(l) for l in open(p)} for p in sys.argv[1:]]
for k, kind in IDS:
    i = [x for x in sorted(c) if x.split('-')[0] == k][0]
    d = open(c[i]['path'], 'rb').read()
    print('%s  %s (%s), tracks %s  [%s]' % (i, c[i]['title'], c[i]['region'], c[i]['tracks'], kind))
    print('    %d bytes  CRC-32 %08X  SHA-256 %s' % (len(d), zlib.crc32(d), hashlib.sha256(d).hexdigest()))
    for n, r in enumerate(runs):
        x = r[i]
        extra = ''.join(' %s=%s' % (f, x[f]) for f in ('driver_family', 'heap_family', 'heap_layout', 'exit_family',
                        'pool', 'pool_bytes', 'replayed_prefix', 'stored', 'record') if f in x)
        print('    run %d: %s%s' % (n + 1, x['result'], extra))
        for line in x.get('log', []): print('        log: %s' % line)
        if 'text' in x: print('        text: %s' % x['text'])
