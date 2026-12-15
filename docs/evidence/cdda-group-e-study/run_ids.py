# SPDX-License-Identifier: GPL-3.0-only
# Group E study: runs a harness that takes one startup program's path (then any fixed arguments) over the named
# corpus ids, read in place; one JSON row per program with its id added. Ids, flags and addresses only.
# usage: B2_CORPUS=... python3 -I run_ids.py OUT.jsonl BINARY [ARG...] -- ID...
import json, os, subprocess, sys
H = os.path.dirname(os.path.abspath(__file__)); EV = os.path.dirname(H)
sys.path.insert(0, os.path.join(EV, 'cdda-b2-study-2026-12-05')); import corpus
out = sys.argv[1]; k = sys.argv.index('--'); binary, extra, want = sys.argv[2], sys.argv[3:k], sys.argv[k+1:]
c = corpus.load()
with open(out, 'w') as f:
    for i in sorted(c):
        if i.split('-')[0] not in want: continue
        row = json.loads(subprocess.run([binary, c[i]['path']] + extra, capture_output=True, text=True, check=True).stdout)
        row['id'] = i; f.write(json.dumps(row, sort_keys=True) + '\n')
