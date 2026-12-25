#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""admitted.py: how many programs K-UI 3ec361b0fabb admits today (round 2's check 6 rows) whose pool ends
exactly at the end of main RAM, and how many cover the stage's window 8CE00000-8CF00000.

usage: python3 -I admitted.py docs/evidence/cdda-early-sdk-pd107-round-2/outputs/check6-route-new.jsonl
A row's pool is the call's R4 ("pool") and R5 ("pool_bytes")."""
import collections, json, sys

rows = [json.loads(l) for l in open(sys.argv[1])]
ready = [r for r in rows if r['result'] == 'READY']
end = [r for r in ready if int(r['pool'], 16) + r['pool_bytes'] == 0x8D000000]
cover = [r for r in ready if int(r['pool'], 16) <= 0x8CE00000 and int(r['pool'], 16) + r['pool_bytes'] >= 0x8CF00000]
print('rows %d, READY %d' % (len(rows), len(ready)))
print('READY with R4 + R5 = 8D000000: %d (heap families %s)' % (len(end), dict(sorted(collections.Counter(r['heap_family'] for r in end).items()))))
print('READY whose pool covers 8CE00000-8CF00000: %d' % len(cover))
print('results: %s' % dict(sorted(collections.Counter(r['result'] for r in rows).items())))
for r in rows:
    if r['id'].startswith('859-'):
        print('POD SpeedZone (US) %s: heap family %d, pool %s + %d' % (r['id'], r['heap_family'], r['pool'], r['pool_bytes']))
