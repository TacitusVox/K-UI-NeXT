#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study: over every program whose start-up call the base run reached, how many have, before that call,
a store through a marked address (and how many of those land in RAM) or a store-queue flush; and which of the
21 rows are among them. usage: fpall.py BASE_JSONL ROWS_JSON"""
import json, sys
kinds = {r['id']: r['kind'] for r in json.load(open(sys.argv[2]))}
n = am = amram = sq = sqram = fw = 0; rows = []
for l in open(sys.argv[1]):
    r = json.loads(l)
    if not r.get('hits'): continue
    h = r['hits'][0]; n += 1
    if h['marked_address_stores']:
        am += 1
        if r['id'] in kinds: rows.append('%s (%s): %d, into RAM %d' % (r['id'].split('-')[0], kinds[r['id']],
                                         h['marked_address_stores'], h['marked_address_stores_to_ram']))
    if h['marked_address_stores_to_ram']: amram += 1
    if h['sq_flushes']: sq += 1
    if h['sq_ram_flushes']: sqram += 1
    if h['fw_marked_bytes']: fw += 1
print('  all programs, base run: reached %d; with a store through a marked address before the call %d, into RAM %d;'
      % (n, am, amram))
print('     with a store-queue flush before the call %d, into RAM %d; with flash bytes marked %d' % (sq, sqram, fw))
print('     of the 21 rows among those with a store through a marked address: %s' % ('; '.join(rows) or 'none'))
