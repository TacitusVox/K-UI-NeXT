# SPDX-License-Identifier: GPL-3.0-only
"""The fixed discs' answers against the records their study pages name (own_readers.py's output).
usage: fixed.py own-after.jsonl"""
import json
import sys
# disc, reader file, start of the record (or of the record's own digest, or its fields) as the study or its evidence has it
WANT = '''007 everyday 89db0b04|008 everyday ad2bbbce|1018 sm 8aed6e06|1019 sm 4a8c7aa6|131 sm b7593320|571 sm e5b57fb8|573 sm 98c55141
1230 m 5e42e69a|1231 m 82492be2|891 m c8ca9c7e|890 m 884fcf07|714 w 09e40bd9|1108 w 1d99ab58|1146 t ff52c72d|launcher-sdo everyday 1cbe6c1a
662 everyday 57ec35c0|1098 rows 95cf94bd|581 rows 50a961c1|582 rows 82b7e877|1252 rows 2532c9e6|607 rows e47fc730|464 rows 705a068c
1218 rows 48c3faa3|1219 rows 8bb6b98d|1220 rows 6aa9a424
1314 vr submit 8C2222AC heap 2 slot 8C0B3388 pool 8C35FA80+00047000 call 8C0B32A4 exits 4 (2) tx AC2DF420 rx AC2D3400
1393 vr submit 8C221C6C heap 2 slot 8C0B2D58 pool 8C35F360+00047000 call 8C0B2C74 exits 4 (2) tx AC2DED20 rx AC2D2D00
launcher-rs r submit 8C2F4278 heap 2 slot 8C212BAC pool 8C3D9500+00047000 call 8C212A9A exits 20 (4)'''
got = {}
for l in open(sys.argv[1]):
    r = json.loads(l); i = r['id'] if r['id'].startswith('launcher') else r['id'].split('-')[0]
    got.setdefault(i, {})[r['room']] = r
bad = 0
for w in WANT.replace('\n', '|').split('|'):
    i, k, want = w.split(' ', 2); d = got[i]
    r = d['7704576']; f, p = r['first'], r['repeat']
    ok = (f['result'] == p['result'] == 'READY' and f['record'] == p['record'] and r['reader'] == k and not r['pin'].startswith('WRONG')
          and (f['record'].startswith(want) or f['digest'].startswith(want) or want in f['fields']) and d['0']['first']['record'] == f['record'])
    bad += not ok
    small = d['4700000']['first']['result']
    print('ok ' if ok else 'BAD', i, 'reader', k, r['build'], 'READY and READY again', '(from the stored record)' if p['hit'] else '(no stored record; made again)',
          'record', f['record'][:16], 'digest', f['digest'][:8], '| room 4,700,000:', small)
print(len(WANT.replace('\n', '|').split('|')), 'discs,', bad, 'bad')
