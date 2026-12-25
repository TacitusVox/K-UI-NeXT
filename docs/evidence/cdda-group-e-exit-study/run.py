# SPDX-License-Identifier: GPL-3.0-only
# Group E exit study: runs one harness over corpus programs, read in place (the B2 study's corpus.py), one JSON row
# per program with its id. Ids, flags and addresses only. All 426 when no id is named.
# usage: B2_CORPUS=... python3 -I run.py OUT.jsonl BINARY [ARG...] [-- ID...]
import json, os, subprocess, sys
H = os.path.dirname(os.path.abspath(__file__)); EV = os.path.dirname(H)
sys.path.insert(0, os.path.join(EV, 'cdda-b2-study-2026-12-05')); import corpus
a = sys.argv[1:]; want = set()
if '--' in a: k = a.index('--'); want = set(a[k + 1:]); a = a[:k]
out, binary, extra = a[0], a[1], a[2:]
c = corpus.load()
with open(out, 'w') as f:
    for i in sorted(c):
        if want and i.split('-')[0] not in want: continue
        row = json.loads(subprocess.run([binary, c[i]['path']] + extra, capture_output=True, text=True, check=True).stdout)
        row['id'] = i; f.write(json.dumps(row, sort_keys=True) + '\n')
