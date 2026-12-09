#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""E/F sizing study: run one host harness over the 426 startup programs and keep its JSON line per corpus id.
The programs are the boot files named in cd-audio-corpus-2026-11-20/games.json, in GAMES_DIR/<id>/<boot>.
Any further arguments are passed to the harness after the program's path.
usage: python3 -I run.py HARNESS GAMES_JSON GAMES_DIR OUT.json [ARG...]"""
import json,os,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
exe,games_json,games_dir,out=sys.argv[1:5]
extra=sys.argv[5:]
games=json.load(open(games_json))
def one(g):
    r=subprocess.run([exe,os.path.join(games_dir,g['id'],g['boot'])]+extra,capture_output=True,text=True)
    try: return g['id'],json.loads(r.stdout)
    except ValueError: return g['id'],{'error':r.returncode}
with ThreadPoolExecutor(8) as pool: rows=dict(pool.map(one,games))
json.dump(rows,open(out,'w'),indent=0,sort_keys=True)
print(len(rows),'rows',sum('error' in r for r in rows.values()),'errors')
