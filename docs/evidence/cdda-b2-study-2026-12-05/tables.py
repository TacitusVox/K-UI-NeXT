#!/usr/bin/env python3
# Study tool (B2): the result tables of this folder, from the harness outputs.
# usage: B2_CORPUS=UNPACKED_DIR python3 -I tables.py PROTO_JSON FULL_PROTO_JSON FULL_PROD_JSON OUTDIR
#   PROTO_JSON       run_proto.py with the binary of proto.c       (the exit check alone, per candidate rule)
#   FULL_PROTO_JSON  run_proto.py with the binary of proto_full.c  (the whole record path, today's rules then the six)
#   FULL_PROD_JSON   run_proto.py with proto_full.c built -DB2_PROD (the unchanged production code)
# Writes group-b.txt, full-path.txt and full-path.json: titles, counts, offsets and digests, no program bytes.
import sys, os, json, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import corpus
X = corpus.load()
R, P, Q = (json.load(open(a)) for a in sys.argv[1:4])
out = sys.argv[4]
RULE = {1: 'a', 2: 'b', 4: 'c', 8: 'd', 32: 'e', 16: 'f'}      # the harness's mask bit -> the study's letter
WHAT = {'a': 'PVR pair alone', 'b': 'PVR pair, ordinary loader', 'c': 'early pair, ordinary loader',
        'd': 'PVR pair, compact loader, firmware check body', 'e': "ordinary pair and loader, the loader's fill halfword 0xffff",
        'f': "PVR pair and PVR loader, one data word of the loader's own pool"}
# The 25 of group B that no rule admits, by reading (scanner_sources.py, census.py, closure.py and the disassembly).
READ = {
 '255-': ('scanner', "exit check passes today; the start-up hook's window: a data word reads like a branch into it"),
 '982-': ('scanner', "exit check passes today; the release hook's window: a data word reads like a branch into it"),
 '1303-': ('scanner', "exit check passes today; the start-up hook's window: a data word reads like a branch into it"),
 '1389-': ('scanner', "exit check passes today; the controller hook's window: a data word reads like a branch into it. A launcher with a loader of its own"),
 '473-': ('scanner', "exit check passes today; the controller hook's window: a data word reads like a branch into it"),
 '496-': ('scanner', "rule c's shape; then the release hook's window: two data words read like branches into it"),
 '1079-': ('scanner', "ordinary pair with the compact loader (no rule of round 1); then the release hook's window: a data word"),
 '1473-': ('scanner', "rule b's shape; then the controller hook's window: a data word reads like a branch into it"),
 '662-': ('scanner', "the second exit's window: a data word reads like a branch into it"),
 '860-': ('scanner', "the loader's window: a data word reads like a branch into it"),
 '1096-': ('scanner', "the second exit's window: a data word reads like a branch into it"),
 '1136-': ('scanner', "the second exit's window (early pair): a data word reads like a branch into it"),
 '483-': ('launcher', 'a launcher or browser disc: firmware calls of its own'),
 '327-': ('launcher', 'a launcher or browser disc: firmware calls of its own'),
 '325-': ('launcher', 'a launcher or browser disc: firmware calls of its own'),
 '355-': ('launcher', 'a launcher or browser disc: firmware calls of its own'),
 '333-': ('launcher', 'a launcher or browser disc: firmware calls of its own'),
 '841-': ('launcher', 'a launcher or browser disc: firmware calls of its own'),
 '022-': ('own', 'ordinary pair with the compact loader, and three more firmware references of its own'),
 '023-': ('own', 'ordinary pair with the compact loader, and three more firmware references of its own'),
 '697-': ('own', 'a restart body of its own that the present witness does not take'),
 '698-': ('own', 'a restart body of its own that the present witness does not take; a hook window trips as well'),
 '282-': ('own', 'a restart body of its own that the present witness does not take; a hook window trips as well'),
 '285-': ('own', 'a restart body of its own that the present witness does not take'),
 '432-': ('own', "two things at once: rule e's fill, and a data word before the pair that reads like a firmware load"),
}
def read(i):
    for k, v in READ.items():
        if i.startswith(k): return v
    return None
B = sorted((i for i in X if X[i]['group'] == 'B'), key=lambda i: (X[i]['title'], X[i]['region'], X[i]['product']))
lines = ["Group B (only the exit check fails): 39 discs, and what the study found for each.",
         "rule a-f: the one rule of round 1 that admits the disc's exit code (full path, hook windows included).",
         "offered: the whole launch check on the host, K-UI's two pool rules for the 284 KiB lease included.", ""]
count = collections.Counter()
for i in B:
    x = X[i]; f = P[i]['r127']
    if f['ok']:
        r = RULE[f['used']]; cls = 'rule ' + r
        strict = P[i]['r63']['ok']
        note = WHAT[r] + ('' if r != 'c' or strict else " (with family 1's standard only; the closure refuses it)")
        note += '; ' + ('NOT offered: the pool rule (pool of %d bytes)' % f['pool'][1] if f['small'] or f['overlap'] else 'offered')
    else:
        cls, note = read(i)
    count[cls] += 1
    lines.append('%-9s %-5s %-16s %-3s %-12s %-44s %s' % (cls, x['tracks'], x['drv'], x['region'], x['product'], x['title'][:44], note))
lines += ['', 'counts: ' + ', '.join('%s %d' % kv for kv in sorted(count.items()))]
open(os.path.join(out, 'group-b.txt'), 'w').write('\n'.join(lines) + '\n')
# the whole record path
today = [i for i in X if Q[i]['r0']['ok']]
assert all((P[i]['r0']['ok'], P[i]['r0'].get('digest')) == (Q[i]['r0']['ok'], Q[i]['r0'].get('digest')) for i in X)
L = ['The whole record path on the host, all %d programs of the corpus.' % len(X), '',
     'Today (production code): %d programs give a record: %s.' % (len(today), ', '.join('%s %d' % kv for kv in sorted(collections.Counter(X[i]['group'] for i in today).items()))),
     '  every one replays; kinds %s; pool overlaps the program %d; pool too small for the 284 KiB lease %d.' % (
        ', '.join('%d: %d' % kv for kv in sorted(collections.Counter(Q[i]['r0']['kind'] for i in today).items())),
        sum(Q[i]['r0']['overlap'] for i in today), sum(Q[i]['r0']['small'] for i in today)),
     '  exit families today: %s.' % ', '.join('%d: %d' % kv for kv in sorted(collections.Counter(Q[i]['r0']['family'] for i in today).items())),
     "The prototype with no rule on gives the same answer and the same record digest as production for all %d." % len(X), '']
for v, text in (('r63', "the six rules, rule c with the whole-body closure"), ('r127', "the six rules, rule c with family 1's standard")):
    same = sum(P[i][v].get('digest') == Q[i]['r0']['digest'] for i in today)
    new = [i for i in X if P[i][v]['ok'] and not Q[i]['r0']['ok']]
    L.append('Second pass, %s: %d of %d records of today unchanged; %d newly resolved (%s).' % (
        text, same, len(today), len(new), ', '.join('%s %d' % kv for kv in sorted(collections.Counter(X[i]['group'] for i in new).items()))))
    for i in sorted(new, key=lambda i: (RULE[P[i][v]['used']], X[i]['title'], X[i]['region'])):
        r = P[i][v]
        L.append('  rule %s family %2d kind %d entries %d at %-34s thunk %-7s pool %8d bytes %-10s replay %s (without the rules: %s)  %-34s %-3s %-12s record %s' % (
            RULE[r['used']], r['family'], r['kind'], r['count'], ','.join(str(e) for e in r['entries']), r['thunk'] or '-', r['pool'][1],
            'pool rule' if r['small'] or r['overlap'] else 'offered', 'yes' if r['replay'] else 'NO', 'yes' if r['replay0'] else 'NO',
            X[i]['title'][:34], X[i]['region'], X[i]['product'], r['digest']))
    L.append('')
open(os.path.join(out, 'full-path.txt'), 'w').write('\n'.join(L))
keep = ('ok', 'used', 'family', 'count', 'entries', 'thunk', 'kind', 'replay', 'replay0', 'digest', 'pool', 'overlap', 'small')
J = {i: dict(group=X[i]['group'], title=X[i]['title'], region=X[i]['region'], product=X[i]['product'],
             today={k: Q[i]['r0'][k] for k in keep if k in Q[i]['r0']},
             rules_closure={k: P[i]['r63'][k] for k in keep if k in P[i]['r63']},
             rules={k: P[i]['r127'][k] for k in keep if k in P[i]['r127']}) for i in sorted(X)}
json.dump(J, open(os.path.join(out, 'full-path.json'), 'w'), indent=0, sort_keys=True)
print(open(os.path.join(out, 'group-b.txt')).read()); print(open(os.path.join(out, 'full-path.txt')).read()[:1500])
