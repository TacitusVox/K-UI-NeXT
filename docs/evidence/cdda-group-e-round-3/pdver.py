# SPDX-License-Identifier: GPL-3.0-only
# Group E round 3 study: the Maple library ("pd Ver x.xx") and allocator ("syMalloc Ver x.xx") version strings of
# every corpus program, read in place, with K-UI's routed answer. Ids, versions and answers only.
# usage: B2_CORPUS=... python3 -I pdver.py REPO ROUTED.jsonl
import json, re, sys
sys.path.insert(0, sys.argv[1] + '/docs/evidence/cdda-b2-study-2026-12-05'); import corpus
md = {g['id']: g for g in json.load(open(sys.argv[1] + '/docs/evidence/cd-audio-corpus-2026-11-20/games.json'))}
R = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[2])}
c = corpus.load()
for i in sorted(c):
    p = open(c[i]['path'], 'rb').read()
    pd = sorted(set(m.group(1).decode() for m in re.finditer(rb'\bpd Ver (\d\.\d\d[a-z]?)', p)))
    sm = sorted(set(m.group(1).decode() for m in re.finditer(rb'syMalloc Ver (\d\.\d\d[a-z]?)', p)))
    print(i, c[i]['tracks'], 'pd=' + ','.join(pd or ['-']), 'syMalloc=' + ','.join(sm or ['-']), R[i]['result'], R[i]['reader'])
