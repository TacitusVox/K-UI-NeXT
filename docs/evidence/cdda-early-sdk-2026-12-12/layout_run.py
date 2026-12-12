# SPDX-License-Identifier: GPL-3.0-only
"""Early-SDK study, questions 1 and 2: run layout_parts.c on each program driver_survey.py found an early
driver in, with the roles it found (initializer, manager cell, static manager, lock cell, server entry,
initializer wrapper, API). Reads the programs in place; prints counts only; writes {id: layout_parts.c's JSON line}.

usage: python3 -I layout_run.py GAMES_DIR LAYOUT_PARTS_BINARY DRIVER.json OUT.json"""
import collections, json, os, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from shlib import REPO, corpus

games, binary, driver, out = sys.argv[1:5]
paths, meta = corpus(games)
drv = json.load(open(driver))
banners = json.load(open(os.path.join(REPO, 'docs/evidence/cdda-coverage-plan-2026-12-09/banners.json')))
rows = {}
for k in sorted(drv):
    r = drv[k]
    if not r['windows']:
        continue
    entry = [e for e in r['entries'] if e][0]
    w = r['windows'][0]
    args = [binary, paths[k], entry, w['cell'], r['static'], w['lock'], r['servers'][0]['entry'], r['wrapper'],
            r['api']]
    p = subprocess.run(args, capture_output=True, text=True, timeout=600)
    if p.returncode:
        raise SystemExit('%s: exit %d' % (k, p.returncode))
    rows[k] = json.loads(p.stdout.strip().splitlines()[-1])
json.dump(rows, open(out, 'w'), indent=1, sort_keys=True)
c = collections.Counter((banners[k]['pd'][0].split()[0], tuple(sorted(v.items()))) for k, v in rows.items())
for key, n in sorted(c.items()):
    print(n, key[0], ' '.join('%s=%s' % x for x in key[1]))
