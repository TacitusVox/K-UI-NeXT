#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""pd 1.07 round 4 spec, the prototype's launch check over the 426 (spec 5, check 4's shape): round 3's
route426.sh rows for the accepted K-UI source (98e7183e) against the prototype (make_r4_proto.py), both with
the accepted reader's bytes (36dda6dc085a, word 0xF80003FF). Exactly Godzilla Generations (502) and Monaco
Grand Prix Racing Simulation 2 (J, 753) go from UNSUPPORTED to READY (driver 5, heap 7/4, exit 21,
replayed), each with round 3's RAM-end line; every other row equal; READY from 180 to 182. Prints ids,
results, record digests and log lines only.
usage: compare.py BASE.jsonl PROTO.jsonl"""
import json, sys
base = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[1])}
new = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[2])}
TWO = {'502', '753'}
num = lambda i: i.split('-')[0]
ok = True
def say(cond, text):
    global ok
    ok &= bool(cond); print('%s %s' % ('PASS' if cond else 'FAIL', text))
say(len(base) == len(new) == 426 and set(base) == set(new), '426 rows in each')
say({r['published'] for r in base.values()} == {r['published'] for r in new.values()} == {'0xf80003ff'},
    'module word 0xf80003ff in both')
diff = {num(i) for i in base if base[i] != new[i]}
say(diff == TWO, 'rows that differ: %s' % ' '.join(sorted(diff, key=int)))
for i in sorted((i for i in new if num(i) in TWO), key=lambda x: int(num(x))):
    r = new[i]
    print('   %s\n     base %s; log: %s\n     new  %s driver %s heap %s/%s exit %s kind %s R4 %s bytes %s replay %s stored %s\n'
          '     record %s\n     log: %s' % (
              i, base[i]['result'], ' | '.join(base[i]['log']), r['result'], r.get('driver_family'),
              r.get('heap_family'), r.get('heap_layout'), r.get('exit_family'), r.get('kind'), r.get('pool'),
              r.get('pool_bytes'), r.get('replay'), r.get('stored'), r.get('record'), ' | '.join(r['log'])))
two = [i for i in new if num(i) in TWO]
say(len(two) == 2 and all(base[i]['result'] == 'UNSUPPORTED' and
                          base[i]['log'] == ['Native reader: SDK not recognized; the stage would stop'] for i in two),
    'the two: UNSUPPORTED, "SDK not recognized", in the base')
say(all(new[i]['result'] == 'READY' and new[i]['driver_family'] == 5 and new[i]['heap_family'] == 7 and
        new[i]['heap_layout'] == 4 and new[i]['exit_family'] == 21 and new[i]['kind'] == 6 and new[i]['replay'] and
        any(l.endswith("ends 32 bytes past main RAM (1.01's last unit)") for l in new[i]['log']) for i in two),
    'the two: READY, family 5, heap 7/4, exit 21, kind 6, replayed, with the RAM-end line')
say(all(any(l == 'Native reader: layout rule D2' for l in new[i]['log']) == (num(i) == '753') for i in two),
    'the D2 line for 753 only')
nb = sum(r['result'] == 'READY' for r in base.values()); nn = sum(r['result'] == 'READY' for r in new.values())
say((nb, nn) == (180, 182), 'READY %d -> %d' % (nb, nn))
print('ALL PASS' if ok else 'SOME FAIL')
