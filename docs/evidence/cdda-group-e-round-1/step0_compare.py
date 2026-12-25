# SPDX-License-Identifier: GPL-3.0-only
"""CD music group E round 1, step 0 and check 4 (docs/cdda-group-e-round-1-spec.md 0, 5): one tree's 426 rows
(step0.sh) against the base's, program by program, first and repeat launch.
Answer fields: result, record, named, hit, builds, sha_bytes, stored key, the "Native reader:" lines, the log's
digest, and the card's files (names, sizes, digests). Lookup fields (the names asked of the card, their digest,
K2's counts, the scan index's size) are reported apart: a rule key added to a list is asked of the card on every
launch that reads that list, which changes no answer.
usage: python3 -I step0_compare.py BASE.jsonl TREE.jsonl [IDS...]  (IDS: the programs whose answers may change)"""
import json, sys, collections
def load(p):
    rows = [json.loads(l) for l in open(p)]
    d = {r['id']: r for r in rows}
    assert len(rows) == len(d) == 426
    return d
a, b = load(sys.argv[1]), load(sys.argv[2])
allowed = set(sys.argv[3:])
assert a.keys() == b.keys()
ANSWER = ('result', 'record', 'named', 'hit', 'builds', 'sha_bytes', 'stored_key', 'lines', 'log_digest')
LOOKUP = ('asked', 'asked_digest', 'asked_preload', 'card_opens', 'card_read_bytes', 'card_stats', 'gmcache_skipped',
          'scan_entries')
for name, rows in (('base', a), ('tree', b)):
    for tag in ('first', 'repeat'):
        c = collections.Counter(r[tag]['result'] for r in rows.values())
        print('%s %s: %s' % (name, tag, ' '.join('%s %d' % kv for kv in sorted(c.items()))))
answer, lookup = [], collections.Counter()
for i in sorted(a):
    files = lambda r: sorted((k, v) for k, v in r.items() if k.startswith('file_') or k == 'card_files')
    diffs = []
    for tag in ('first', 'repeat'):
        for k in ANSWER:
            if a[i][tag].get(k) != b[i][tag].get(k):
                diffs.append('%s.%s %s -> %s' % (tag, k, json.dumps(a[i][tag].get(k)), json.dumps(b[i][tag].get(k))))
        for k in LOOKUP:
            if a[i][tag].get(k) != b[i][tag].get(k): lookup[(tag, k)] += 1
    if files(a[i]) != files(b[i]): diffs.append('card files %s -> %s' % (files(a[i]), files(b[i])))
    if a[i]['bytes'] != b[i]['bytes']: diffs.append('bytes')
    if diffs: answer.append((i, diffs))
print('rows whose answers differ: %d' % len(answer))
for i, d in answer:
    print('  %s%s' % (i, '' if not allowed or i.split('-')[0] in allowed else '  (NOT EXPECTED)'))
    for x in d: print('    ' + x)
print('lookup-only fields differing (rows): %s' % (', '.join('%s.%s %d' % (t, k, n) for (t, k), n in sorted(lookup.items())) or 'none'))
unexpected = [i for i, _ in answer if allowed and i.split('-')[0] not in allowed]
print('rows differing outside %s: %d' % (' '.join(sorted(allowed)) or '(none named)', len(unexpected)))
print('READY first launch: base %d, tree %d' % (sum(r['first']['result'] == 'READY' for r in a.values()),
                                               sum(r['first']['result'] == 'READY' for r in b.values())))
