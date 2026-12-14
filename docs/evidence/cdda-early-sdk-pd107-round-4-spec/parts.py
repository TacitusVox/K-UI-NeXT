#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""parts.py: the pd 1.07 round 4 spec's per-commit reach (4, and 5 check 4): route426.sh's rows for the
accepted source (98e7183e), for the prototype with the wrapper form alone (commit 1), with D2 for family 5
and the row alone (commit 2), and with both. Each part changes only its own program, and the rows with both
are each part's rows. Ids, results, record digests and log lines only.
usage: parts.py BASE.jsonl GODZILLA.jsonl MONACO.jsonl BOTH.jsonl"""
import json, sys
load = lambda p: {json.loads(l)['id']: json.loads(l) for l in open(p)}
base, god, mon, both = (load(p) for p in sys.argv[1:5])
num = lambda i: i.split('-')[0]
for name, rows in (('wrapper form alone (commit 1)', god), ('D2 for family 5 and the row alone (commit 2)', mon)):
    diff = sorted((i for i in base if base[i] != rows[i]), key=lambda x: int(num(x)))
    ready = sum(r['result'] == 'READY' for r in rows.values())
    print('%s: rows that differ from 98e7183e: %s; READY %d' % (name, ' '.join(num(i) for i in diff), ready))
    for i in diff:
        r = rows[i]
        print('   %s %s record %s stored %s; log: %s' % (num(i), r['result'], r.get('record', '')[:16], r.get('stored'),
                                                       ' | '.join(r['log'])))
same = all(both[i] == (god[i] if num(i) == '502' else mon[i] if num(i) == '753' else base[i]) for i in base)
print('both parts: each row equals the row of the part that reaches it, and the base elsewhere: %s' % same)
