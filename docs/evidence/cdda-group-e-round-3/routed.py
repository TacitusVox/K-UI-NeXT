# SPDX-License-Identifier: GPL-3.0-only
# Group E round 3 study: K-UI's answer per program with its trial selector. The standard reader's answer
# (real_route_prod.sh), replaced for the 14 C-L trial rows by the answer on that row's own kit reader.
# Prints one JSON row per program in the launch check's route form ({id, result, log}).
# usage: python3 -I routed.py STD.jsonl KIT.jsonl...
import json, sys
rows = {}
for l in open(sys.argv[1]):
    r = json.loads(l); rows[r['id']] = {'id': r['id'], 'result': r['first']['result'], 'log': r['first']['lines'], 'reader': 'std'}
for f in sys.argv[2:]:
    kit = f.rsplit('/', 1)[-1].split('.')[0]
    for l in open(f):
        r = json.loads(l); rows[r['id']] = {'id': r['id'], 'result': r['first']['result'], 'log': r['first']['lines'], 'reader': kit}
for i in sorted(rows): print(json.dumps(rows[i], sort_keys=True))
