#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""pd 1.07 round 2, checks 3 to 5: compare k107.sh's base and new rows over the 426, against the study's
landing107.json (pools, the exit scan) and the spec's counts. Prints ids, counts and addresses only.
usage: k107_compare.py BASE.jsonl NEW.jsonl LANDING107.json"""
import json, sys
base = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[1])}
new = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[2])}
land = json.load(open(sys.argv[3]))
TEN = {'1107', '1315', '502', '583', '753', '868', '869', '870', '940', '941'}
ELEVEN = TEN | {'292'}
tf = lambda v: "true" if v else "false"
num = lambda i: i.split('-')[0]
ok = True
def say(cond, text):
    global ok
    ok &= bool(cond); print('%s %s' % ('PASS' if cond else 'FAIL', text))
assert set(base) == set(new) and len(base) == 426
# Check 3: the driver.
resolved = {i for i, r in new.items() if 'pd107_family' in r}
say({num(i) for i in resolved} == TEN, 'check 3: pd 1.07 discovery resolves in exactly the ten: %s' % ' '.join(sorted(num(i) for i in resolved)))
say(all(new[i]['pd107_family'] == 5 for i in resolved), 'check 3: family 5 in each')
for k in ('today', 'today_family', 'today_layout', 'pd109', 'pd109_family', 'pd109_layout'):
    diff = [i for i in base if base[i].get(k) != new[i].get(k)]
    say(not diff, 'check 3: %s unchanged in 426 of 426 (%d differ)' % (k, len(diff)))
lay = {num(i) for i, r in new.items() if r.get('pd107_layout')}
say(lay == TEN - {'753'}, 'check 3: the layout passes in nine, not Monaco 753: %s' % ' '.join(sorted(lay)))
say(all(new[i].get('gun_flag') == '00000000' for i in new if new[i].get('pd107_layout')), 'check 3: gun_flag 0 in each')
# Check 4: the allocator.
v101 = {i for i, r in new.items() if r.get('heap101') == 1}
say({num(i) for i in v101} == ELEVEN, 'check 4: syMalloc 1.01 found in exactly 11: %s' % ' '.join(sorted(num(i) for i in v101)))
say(all(new[i]['heap101_family'] == 7 and new[i]['heap101_layout'] == 4 for i in v101), 'check 4: family 7, layout 4 in each')
for i in sorted(v101, key=lambda x: int(num(x))):
    r = new[i]; L = land.get(i, {})
    got = (r.get('heap101_pool'), r.get('heap101_pool_bytes')) if r.get('heap101_call') else None
    want = ('%08x' % L['call_pool'][0], L['call_pool'][1]) if L.get('call') else None
    say(got == want, 'check 4: %-48s call %s pool %s (landing107: %s)' % (i, tf(r.get('heap101_call')), got, want))
for k in ('heap', 'heap_family', 'heap_call', 'heap_pool', 'heap_pool_bytes', 'heap201', 'heap201_family', 'heap201_call', 'heap201_pool'):
    diff = [i for i in base if base[i].get(k) != new[i].get(k)]
    say(not diff, 'check 4: %s unchanged in 426 of 426 (%d differ)' % (k, len(diff)))
nov = [i for i in new if i not in v101 and new[i].get('heap101') != 0]
say(not nov, 'check 4: the 1.01 scan gives NONE in the other 415 (%d not)' % len(nov))
# Check 5: the exits.
f21 = {i for i, r in new.items() if 21 in (r.get('exit_rules_family'), r.get('exit_proof_family'))}
say({num(i) for i in f21} == TEN, 'check 5: family 21 in exactly the ten: %s' % ' '.join(sorted(num(i) for i in f21)))
plain = {num(i) for i in f21 if new[i].get('exit_rules_family') == 21}
proof = {num(i) for i in f21 if new[i].get('exit_rules_family') != 21 and new[i].get('exit_proof_family') == 21}
lplain = {num(i) for i, L in land.items() if num(i) in TEN and L.get('pair_scan')}
lproof = {num(i) for i, L in land.items() if num(i) in TEN and not L.get('pair_scan') and L.get('pair_scan_islands')}
say(plain == lplain and proof == lproof, 'check 5: plain %d (%s), by the island proof %d (%s); landing107 plain %d, islands %d' % (
    len(plain), ' '.join(sorted(plain)), len(proof), ' '.join(sorted(proof)), len(lplain), len(lproof)))
for k in ('exit_first', 'exit_first_family', 'exit_rules', 'exit_rules_family', 'exit_proof', 'exit_proof_family'):
    diff = [i for i in base if num(i) not in TEN and base[i].get(k) != new[i].get(k)]
    say(not diff, 'check 5: %s unchanged in the other 416 (%d differ)' % (k, len(diff)))
print('ALL PASS' if ok else 'SOME FAIL')
