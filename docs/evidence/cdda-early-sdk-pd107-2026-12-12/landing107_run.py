# SPDX-License-Identifier: GPL-3.0-only
"""pd 1.07 study, question 4: run landing107.c on each program with syMalloc 1.01 (heap101.py), with the pd 1.07
submit window drv107.py found in it and the pd 1.07 exit pair exit107.py found in it (0 where there is none).
Reads the programs in place; prints counts only; writes {id: landing107.c's JSON line}.

usage: python3 -I landing107_run.py GAMES_DIR LANDING_BINARY DRV107.json HEAP101.json EXIT107.json RULE_BITS
       STAGE_END OUT.json"""
import json, os, subprocess, sys
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'cdda-early-sdk-2026-12-12'))
from shlib import corpus

games, binary, drv_json, heap_json, exit_json, bits, stage_end, out = sys.argv[1:9]
paths, meta = corpus(games)
drv = json.load(open(drv_json))['programs']
heap = json.load(open(heap_json))['programs']
exits = json.load(open(exit_json))
rows = {}
for k in sorted(heap):
    f = drv.get(k, {}).get('facts') or {}
    submit = f.get('S', '0')
    first = exits.get(k, {}).get('first', '0')
    r = subprocess.run([binary, paths[k], submit, heap[k]['initializer'], bits, stage_end, first],
                       capture_output=True, text=True, timeout=600)
    if r.returncode:
        raise SystemExit('%s: exit %d' % (k, r.returncode))
    rows[k] = json.loads(r.stdout.strip().splitlines()[-1])
    rows[k]['submit'] = submit
    rows[k]['first_exit'] = first
json.dump(rows, open(out, 'w'), indent=1, sort_keys=True)
print('%d programs' % len(rows))
