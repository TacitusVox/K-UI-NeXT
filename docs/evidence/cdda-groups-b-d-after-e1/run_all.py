#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""B/D after E1 study: run one harness over the owner's 426 startup programs, read in place.
usage: python3 -I run_all.py REPO BUNDLE HARNESS OUT.json [ARG...]
BUNDLE is the unpacked CD-audio bundle of 20 November (the folder with library.json and games/). The corpus
table is the B2 study's corpus.py. Output: {id: {title, region, product, tracks, drv, plan, gates}}; the gates
are the harness's JSON line. Prints counts only."""
import json, os, subprocess, sys, importlib.util
from concurrent.futures import ThreadPoolExecutor
repo, bundle, harness, out = sys.argv[1:5]
extra = sys.argv[5:]
os.environ['B2_CORPUS'] = bundle
spec = importlib.util.spec_from_file_location('corpus', os.path.join(repo, 'docs/evidence/cdda-b2-study-2026-12-05/corpus.py'))
corpus = importlib.util.module_from_spec(spec); spec.loader.exec_module(corpus)
c = corpus.load()
assert len(c) == 426, len(c)
def one(k):
    r = subprocess.run([harness, c[k]['path']] + extra, capture_output=True, text=True, timeout=600)
    if r.returncode:
        raise SystemExit('%s: exit %d' % (k, r.returncode))
    return k, json.loads(r.stdout.strip().splitlines()[-1])
rows = {}
with ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as pool:
    for k, g in pool.map(one, sorted(c)):
        v = c[k]
        rows[k] = dict(title=v['title'], region=v['region'], product=v['product'], tracks=v['tracks'], drv=v['drv'],
                       plan=v['group'], gates=g)
json.dump(rows, open(out, 'w'), indent=1, sort_keys=True)
print('%d programs' % len(rows))
