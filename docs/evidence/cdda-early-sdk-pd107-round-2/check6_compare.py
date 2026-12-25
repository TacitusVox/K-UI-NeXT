#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""pd 1.07 round 2, check 6: route426.sh's rows, the base K-UI (d72ce8cb) against the round's, both with the packaged
reader's bytes. Exactly 868, 869 and 870 gain a record; the other seven of the ten are refused as the spec's 3.10
says (five at the pool's span, Godzilla and Monaco before it); every other row (record digest, families, pool, log,
text) equal. Prints ids, results and log lines only.
usage: check6_compare.py BASE.jsonl NEW.jsonl"""
import json, sys
base = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[1])}
new = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[2])}
TEN = {'1107', '1315', '502', '583', '753', '868', '869', '870', '940', '941'}
num = lambda i: i.split('-')[0]
ok = True
def say(cond, text):
    global ok
    ok &= bool(cond); print('%s %s' % ('PASS' if cond else 'FAIL', text))
say(len(base) == len(new) == 426 and set(base) == set(new), '426 rows in each')
say(len({r['published'] for r in list(base.values()) + list(new.values())}) == 1, 'one module word in both: %s' %
    sorted({r['published'] for r in new.values()}))
diff = {num(i) for i in base if base[i] != new[i]}
say(diff <= TEN, 'rows that differ are among the ten: %s' % ' '.join(sorted(diff, key=int)))
gained = {num(i) for i in new if new[i]['result'] == 'READY' and base[i]['result'] != 'READY'}
say(gained == {'868', '869', '870'}, 'gain a record: %s' % ' '.join(sorted(gained, key=int)))
for i in sorted((i for i in new if num(i) in TEN), key=lambda x: int(num(x))):
    r = new[i]
    extra = ' driver %s heap %s/%s exit %s pool %s+%s record %s replay %s stored %s' % (
        r.get('driver_family'), r.get('heap_family'), r.get('heap_layout'), r.get('exit_family'), r.get('pool'),
        r.get('pool_bytes'), r.get('record', '')[:16], r.get('replay'), r.get('stored')) if r['result'] == 'READY' else ''
    print('   %-48s base %-12s new %-12s%s; log: %s' % (i, base[i]['result'], r['result'], extra, ' | '.join(r['log'])))
past = {num(i) for i in new if any('ends past main RAM' in l for l in new[i]['log'])}
say(past == {'1107', '1315', '583', '940', '941'} and all(new[i]['result'] == 'UNSUPPORTED' for i in new if num(i) in past),
    "five refused at the pool's span (ends past main RAM): %s" % ' '.join(sorted(past, key=int)))
gm = [i for i in new if num(i) in ('502', '753')]
say(all(new[i] == base[i] and new[i]['result'] == 'UNSUPPORTED' for i in gm),
    "Godzilla 502 and Monaco 753 refused before the pool (no proved start-up call), as the base K-UI refuses them: %s" %
    ' | '.join(new[i]['log'][0] for i in gm))
ready = [new[i] for i in new if num(i) in ('868', '869', '870')]
say(all(r['driver_family'] == 5 and r['heap_family'] == 7 and r['heap_layout'] == 4 and r['exit_family'] == 21 and
        r['replay'] and r['stored'] for r in ready), 'the three: family 5, heap 7/4, exit 21, replayed and stored')
print('ALL PASS' if ok else 'SOME FAIL')
