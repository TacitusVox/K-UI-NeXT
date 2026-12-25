# SPDX-License-Identifier: GPL-3.0-only
"""pd 1.07 study, question 2: run layout107.c on each program with one pd 1.07 window (drv107.py), with the
pd 1.07 controller API drv107.py found. Reads the programs in place; prints counts only; writes {id: layout107.c's
JSON line}.

usage: python3 -I layout107_run.py GAMES_DIR LAYOUT_BINARY DRV107.json OUT.json"""
import collections, json, os, subprocess, sys
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'cdda-early-sdk-2026-12-12'))
from shlib import corpus

games, binary, drv_json, out = sys.argv[1:5]
paths, meta = corpus(games)
drv = json.load(open(drv_json))['programs']
rows = {}
for k in sorted(drv):
    f = drv[k].get('facts')
    if not f or not f.get('api'):
        continue
    r = subprocess.run([binary, paths[k], f['api']], capture_output=True, text=True, timeout=600)
    if r.returncode:
        raise SystemExit('%s: exit %d' % (k, r.returncode))
    rows[k] = json.loads(r.stdout.strip().splitlines()[-1])
json.dump(rows, open(out, 'w'), indent=1, sort_keys=True)
print('%d programs' % len(rows))
for s, n in collections.Counter(tuple((x, r[x]) for x in ('timers', 'first', 'r1', 'r5', 'tail', 'store_d2'))
                                for r in rows.values()).most_common():
    print('  %2d %s' % (n, ' '.join('%s=%s' % x for x in s)))
