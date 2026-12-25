#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""pd 1.07 round 4, check 4 (docs/cdda-early-sdk-pd107-round-4-spec.md 5): K-UI's launch check over the 426 by
round 3's route426.sh, the accepted source (98e7183e) against a build commit, both with the packaged reader's
bytes (36dda6dc085a, word 0xF80003FF). After commit 1 only Godzilla Generations (502) changes; after commit 2
also Monaco Grand Prix Racing Simulation 2 (J, 753). Each changed row: UNSUPPORTED to READY, driver 5, heap
7/4, exit 21, kind 6, replayed, not stored, the prototype's record digest, the RAM-end line; 502 with the
wrapper line, 753 with the D2 line. Every other row equal. Ids, results, digests and log lines only.
usage: check4_compare.py BASE.jsonl COMMIT.jsonl 1|2"""
import json, sys
load = lambda p: {json.loads(l)['id']: json.loads(l) for l in open(p)}
base, new, commit = load(sys.argv[1]), load(sys.argv[2]), sys.argv[3]
num = lambda i: i.split('-')[0]
WANT = {'502': '1b872102c042b8a9d7529d570b3367b9b948c7f9a7418122163770c548361444',
        '753': '943ba4775eecbf2a30f08648c24d8e13d2a1d96020a4d57efe753e721be17561'}
if commit == '1': WANT.pop('753')
WRAP, D2 = 'Native reader: start-up call through a wrapper', 'Native reader: layout rule D2'
ok = True
def say(cond, text):
    global ok
    ok &= bool(cond); print('%s %s' % ('PASS' if cond else 'FAIL', text))
say(len(base) == len(new) == 426 and set(base) == set(new), '426 rows in each')
say({r['published'] for r in base.values()} == {r['published'] for r in new.values()} == {'0xf80003ff'},
    'module word 0xf80003ff in both')
diff = {num(i) for i in base if base[i] != new[i]}
say(diff == set(WANT), 'rows that differ: %s (want %s)' % (' '.join(sorted(diff, key=int)), ' '.join(sorted(WANT))))
ready = lambda rows: sum(r['result'] == 'READY' for r in rows.values())
say(ready(new) == ready(base) + len(WANT), 'READY %d to %d' % (ready(base), ready(new)))
for i in sorted((i for i in new if num(i) in WANT), key=lambda x: int(num(x))):
    r, n = new[i], num(i)
    print('   %s\n     base %s; log: %s\n     new  %s driver %s heap %s/%s exit %s kind %s R4 %s bytes %s replay %s stored %s\n'
          '     record %s\n     log: %s' % (
              i, base[i]['result'], ' | '.join(base[i]['log']), r['result'], r.get('driver_family'),
              r.get('heap_family'), r.get('heap_layout'), r.get('exit_family'), r.get('kind'), r.get('pool'),
              r.get('pool_bytes'), r.get('replay'), r.get('stored'), r.get('record'), ' | '.join(r['log'])))
    say(base[i]['result'] == 'UNSUPPORTED', '%s UNSUPPORTED in the base' % n)
    say(r['result'] == 'READY' and r['driver_family'] == 5 and r['heap_family'] == 7 and r['heap_layout'] == 4 and
        r['exit_family'] == 21 and r['kind'] == 6 and r['replay'] and not r['stored'],
        '%s READY, driver 5, heap 7/4, exit 21, kind 6, replayed, not stored' % n)
    say(r.get('record') == WANT[n], '%s record equals the prototype\'s %s' % (n, WANT[n][:16]))
    say(any(l.endswith("ends 32 bytes past main RAM (1.01's last unit)") for l in r['log']), '%s the RAM-end line' % n)
    say((WRAP in r['log']) == (n == '502') and (D2 in r['log']) == (n == '753'),
        '%s %s' % (n, 'the wrapper line, no D2 line' if n == '502' else 'the D2 line, no wrapper line'))
say(not any(WRAP in r['log'] for i, r in new.items() if num(i) != '502'), 'no other row logs the wrapper line')
d2 = lambda rows: sorted(num(i) for i, r in rows.items() if D2 in r['log'] and num(i) not in WANT)
say(d2(new) == d2(base), 'the D2 line elsewhere as in the base (family 2: %s)' % ' '.join(d2(base)))
print('ALL PASS' if ok else 'SOME FAIL')
sys.exit(0 if ok else 1)
