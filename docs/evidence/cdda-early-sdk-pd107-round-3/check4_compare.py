#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""pd 1.07 round 3, check 4 (docs/cdda-early-sdk-pd107-round-3-spec.md 5): route426.sh's rows, the base K-UI
(3ec361b0) with the base reader's bytes (372697beaff9, word 0xF00003FF) against this round's K-UI with the new
reader's bytes (word 0xF80003FF). Exactly 583, 940, 941, 1107 and 1315 go from UNSUPPORTED to READY (driver 5,
heap 7/4, exit 21, replayed, stored), each with the new log line; every other row (record digest, families,
pool, log, text) equal apart from the module word; 868 to 870 as before; Dream Passport 292, Godzilla 502 and
Monaco 753 refused as before; READY from 175 to 180. Prints ids, results and log lines only.
usage: check4_compare.py BASE.jsonl NEW.jsonl"""
import json, sys
base = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[1])}
new = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[2])}
FIVE = {'583', '940', '941', '1107', '1315'}
num = lambda i: i.split('-')[0]
ok = True
def say(cond, text):
    global ok
    ok &= bool(cond); print('%s %s' % ('PASS' if cond else 'FAIL', text))
say(len(base) == len(new) == 426 and set(base) == set(new), '426 rows in each')
say({r['published'] for r in base.values()} == {'0xf00003ff'} and {r['published'] for r in new.values()} == {'0xf80003ff'},
    'module word: base %s, new %s' % (sorted({r['published'] for r in base.values()}),
                                      sorted({r['published'] for r in new.values()})))
strip = lambda r: {k: v for k, v in r.items() if k != 'published'}
diff = {num(i) for i in base if strip(base[i]) != strip(new[i])}
say(diff == FIVE, 'rows that differ apart from the word: %s' % ' '.join(sorted(diff, key=int)))
for i in sorted((i for i in new if num(i) in FIVE | {'868', '869', '870', '292', '502', '753'}), key=lambda x: int(num(x))):
    r = new[i]
    extra = ' driver %s heap %s/%s exit %s pool %s+%s record %s replay %s stored %s' % (
        r.get('driver_family'), r.get('heap_family'), r.get('heap_layout'), r.get('exit_family'), r.get('pool'),
        r.get('pool_bytes'), r.get('record', '')[:16], r.get('replay'), r.get('stored')) if r['result'] == 'READY' else ''
    print('   %-48s base %-12s new %-12s%s; log: %s' % (i, base[i]['result'], r['result'], extra, ' | '.join(r['log'])))
five = [i for i in new if num(i) in FIVE]
say(len(five) == 5 and all(base[i]['result'] == 'UNSUPPORTED' and any('ends past main RAM' in l for l in base[i]['log'])
                           for i in five), 'the five: UNSUPPORTED at the pool\'s span in the base')
say(all(new[i]['result'] == 'READY' and new[i]['driver_family'] == 5 and new[i]['heap_family'] == 7 and
        new[i]['heap_layout'] == 4 and new[i]['exit_family'] == 21 and new[i]['replay'] and new[i]['stored'] and
        any(l.endswith("ends 32 bytes past main RAM (1.01's last unit)") for l in new[i]['log']) and
        not any(l.endswith('ends past main RAM') for l in new[i]['log']) for i in five),
    'the five: READY, family 5, heap 7/4, exit 21, replayed and stored, with the new line')
lines = {num(i) for i in new if any('ends 32 bytes past main RAM' in l for l in new[i]['log'])}
say(lines == FIVE, 'the new line in exactly: %s' % ' '.join(sorted(lines, key=int)))
say(all(new[i]['result'] == 'READY' for i in new if num(i) in ('868', '869', '870')), '868 to 870 READY as before')
say(all(new[i]['result'] != 'READY' for i in new if num(i) in ('292', '502', '753')), '292, 502 and 753 refused as before')
nb = sum(r['result'] == 'READY' for r in base.values()); nn = sum(r['result'] == 'READY' for r in new.values())
say((nb, nn) == (175, 180), 'READY %d -> %d' % (nb, nn))
print('ALL PASS' if ok else 'SOME FAIL')
