#!/usr/bin/env python3
"""Study tool (B2). usage: python3 -I run_proto.py UNPACKED_DIR PROTO_BINARY OUT_JSON
Runs the prototype harness over every program of the corpus (read in place) and stores its answers by disc id."""
import sys, os, json, subprocess
from concurrent.futures import ThreadPoolExecutor
un, exe, out = sys.argv[1:4]
lib = json.load(open(os.path.join(un, 'library.json')))
new = {g['slug']: g for g in lib['games'] if g['status'] == 'bundled'}
def one(i):
    path = os.path.join(un, 'games', i, *new[i]['boot_path'].split('/'))
    run = subprocess.run([exe, path], capture_output=True, text=True)
    return i, (json.loads(run.stdout) if run.returncode == 0 else None)
with ThreadPoolExecutor(8) as ex: rows = dict(ex.map(one, sorted(new)))
json.dump(rows, open(out, 'w'))
print(len(rows), 'programs;', sum(1 for r in rows.values() if r is None), 'the harness could not read')
