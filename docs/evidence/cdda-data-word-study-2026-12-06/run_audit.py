#!/usr/bin/env python3
"""Study tool (data-word proof). usage: python3 -I run_audit.py UNPACKED_DIR AUDIT_BINARY FULL_JSON OUT_JSON MOVA [WEAK]
Runs dw_audit over every program (read in place, to the extent the record path uses) and stores its counts."""
import sys, os, json, subprocess
from concurrent.futures import ThreadPoolExecutor
un, exe, full, out, mova, *weak = sys.argv[1:]
lib = json.load(open(os.path.join(un, 'library.json')))
new = {g['slug']: g for g in lib['games'] if g['status'] == 'bundled'}
F = json.load(open(full))
def one(i):
    path = os.path.join(un, 'games', i, *new[i]['boot_path'].split('/'))
    run = subprocess.run([exe, path, str(F[i]['extent']), mova] + weak, capture_output=True, text=True)
    return i, (json.loads(run.stdout) if run.returncode == 0 else None)
with ThreadPoolExecutor(8) as ex: rows = dict(ex.map(one, sorted(new)))
json.dump(rows, open(out, 'w'))
bad = [i for i, r in rows.items() if r is None]
print(len(rows), 'programs;', len(bad), 'unread;', 'overlap in', sum(1 for r in rows.values() if r and r['overlap']),
      'programs; islands alive', sum(r['alive'] for r in rows.values() if r), 'of', sum(r['candidates'] for r in rows.values() if r),
      '; reached halfwords', sum(r['reached_halfwords'] for r in rows.values() if r), 'of', sum(r['bytes']//2 for r in rows.values() if r))
