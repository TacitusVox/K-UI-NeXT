#!/usr/bin/env python3
"""C/D study tool. usage: B2_CORPUS=... python3 -I run_gates.py REPO GATES_BINARY STAGE_END OUT_JSON
Runs the per-gate harness over every startup program of the corpus (read in place); stores its answer by disc id
with the plan's group of 4 December."""
import sys, os, json, subprocess
from concurrent.futures import ThreadPoolExecutor
repo, exe, end, out = sys.argv[1:5]
sys.path.insert(0, os.path.join(repo, 'docs/evidence/cdda-b2-study-2026-12-05'))
import corpus
c = corpus.load()
def one(i):
    g = c[i]
    run = subprocess.run([exe, g['path'], end], capture_output=True, text=True)
    row = json.loads(run.stdout) if run.returncode == 0 else None
    return i, dict(plan=g['group'], title=g['title'], region=g['region'], product=g['product'], drv=g['drv'],
                   tracks=g['tracks'], gates=row)
with ThreadPoolExecutor(8) as ex: rows = dict(ex.map(one, sorted(c)))
json.dump(rows, open(out, 'w'), indent=0, sort_keys=True)
print(len(rows), 'programs;', sum(1 for r in rows.values() if r['gates'] is None), 'unread')
