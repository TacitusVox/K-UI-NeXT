#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""routes_differ.py BEFORE.jsonl AFTER.jsonl : which programs' whole answer (result, record, stored record, log lines,
files asked for, bytes hashed) differs between two routes_rows.sh runs, and the counts of each result."""
import collections
import json
import sys


def rows(path):
    return {r['id']: r for r in map(json.loads, open(path))}


a, b = rows(sys.argv[1]), rows(sys.argv[2])
assert a.keys() == b.keys(), 'not the same programs'
for name, r in (('before', a), ('after', b)):
    print(name, len(r), 'programs:', dict(sorted(collections.Counter(x['first']['result'] for x in r.values()).items())))
changed = [i for i in sorted(a) if a[i] != b[i]]
print(len(changed), 'programs whose answer differs:')
for i in changed:
    for name, r in (('before', a[i]), ('after', b[i])):
        f = r['first']
        print(f"  {i} {name}: {f['result']}", 'record ' + f['record'][:16] if 'record' in f else 'no record',
              'stored' if r['card_files'] else 'not stored', f['lines'])
