#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study: what the start-up model could not work out before each program's start-up call. From the base
run: hardware reads, firmware calls and the bytes the flash calls marked, branches on a marked T, floating-point
work, stores through a marked address, store-queue flushes, and SR at the call. From seedw.py's rows, where the
program has one: the most stores through a marked address under any seed, and how many landed in RAM.
usage: fptab.py BASE_JSONL SEEDW_JSONL number..."""
import json, sys
base = {}
for l in open(sys.argv[1]):
    r = json.loads(l); base[r['id'].split('-')[0]] = r
seedw = {}
for l in open(sys.argv[2]):
    r = json.loads(l); seedw[r['id'].split('-')[0]] = r
for n in sys.argv[3:]:
    r = base[n]; h = r['hits'][0]; f = h['fp']
    print('  %s' % r['id'][:52])
    print('     base run: hardware reads %d; firmware calls %d (flash bytes marked %d); branches on a marked T %d; SR %s'
          % (h['hw_reads'], h['firmware_calls'], h['fw_marked_bytes'], h['marked_branches'], h['sr']))
    print('       floating point: loads %d, stores %d, register moves %d, arithmetic %d, conversions %d, compares %d (%d marked)'
          % (f['loads'], f['stores'], f['moves'], f['arithmetic'], f['conversions'], f['compares'], f['compares_marked']))
    print('       stores through a marked address %d (%d into RAM); store-queue flushes %d (%d into RAM)'
          % (h['marked_address_stores'], h['marked_address_stores_to_ram'], h['sq_flushes'], h['sq_ram_flushes']))
    if n not in seedw:
        print('     seeds: not run by seedw.py'); continue
    ok = [s for s in seedw[n]['seeds'].values() if s['reached']]
    m = max(ok, key=lambda s: s['marked_address_stores'])
    print('     seeds 1 to 6 (%d reached): branches on a marked T %d to %d; stores through a marked address at most %d'
          ' (first at %s), into RAM at most %d; store-queue flushes into RAM at most %d'
          % (len(ok), min(s['marked_branches'] for s in ok), max(s['marked_branches'] for s in ok),
             m['marked_address_stores'], m['first_marked_address_store'] if m['marked_address_stores'] else 'none',
             max(s['marked_address_stores_to_ram'] for s in ok), max(s['sq_ram_flushes'] for s in ok)))
