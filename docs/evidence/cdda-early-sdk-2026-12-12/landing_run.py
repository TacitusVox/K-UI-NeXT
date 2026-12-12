# SPDX-License-Identifier: GPL-3.0-only
"""Early-SDK study, question 3: run landing.c on each program driver_survey.py found an early driver in.

Gives landing.c the program, its submit window from driver_survey.py's output and, where the F-1 study's
model reached the allocator's start-up call (docs/evidence/cdda-f1-study-2026-12-11/model-base.jsonl), the
model's pool. Reads the programs in place; prints counts only; writes {id: landing.c's JSON line}.

usage: python3 -I landing_run.py GAMES_DIR LANDING_BINARY DRIVER.json RULE_BITS STAGE_END OUT.json"""
import json, os, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from shlib import REPO, corpus

games, binary, driver, bits, stage_end, out = sys.argv[1:7]
paths, meta = corpus(games)
drv = json.load(open(driver))
model = {}
for line in open(os.path.join(REPO, 'docs/evidence/cdda-f1-study-2026-12-11/model-base.jsonl')):
    r = json.loads(line)
    model[r['id']] = r
rows = {}
for k in sorted(drv):
    if not drv[k]['windows']:
        continue
    args = [binary, paths[k], drv[k]['windows'][0]['submit'], bits, stage_end]
    hits = model.get(k, {}).get('hits', [])
    if len(hits) == 1:
        args += [hits[0]['r4'], hits[0]['r5']]
    r = subprocess.run(args, capture_output=True, text=True, timeout=600)
    if r.returncode:
        raise SystemExit('%s: exit %d' % (k, r.returncode))
    rows[k] = json.loads(r.stdout.strip().splitlines()[-1])
    rows[k]['model_hits'] = len(hits)
json.dump(rows, open(out, 'w'), indent=1, sort_keys=True)
print('%d programs' % len(rows))
