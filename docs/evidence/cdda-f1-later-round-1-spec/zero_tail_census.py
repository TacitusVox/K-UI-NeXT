# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds, round 1 spec 3.2: every program of the 426 whose file ends in the word 0xDEADDEAD, with its
CD audio tracks, size, the marker's address, the words of the file that name the marker (any of P0/P1/P2) and the
registers the PC-relative long loads of those words go to, the zero run before the marker (from the first byte of
the run, rounded up to 32 bytes of address; it takes in the zero BSS the file carries, so it is not the tail: a
reviewed row names the prefix) and today's answer of K-UI's launch check (a route426 output).
Ids, sizes, addresses and answers only; never program bytes. Read in place.
usage: B2_CORPUS=... zero_tail_census.py TODAY.jsonl"""
import json, os, struct, sys, collections
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'cdda-b2-study-2026-12-05'))
import corpus
LOAD = 0x8c010000
c = corpus.load()
today = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[1])}
rows = []
for i in sorted(c):
    d = open(c[i]['path'], 'rb').read(); n = len(d)
    if n < 8 or n % 4 or struct.unpack_from('<I', d, n - 4)[0] != 0xdeaddead: continue
    mark = (LOAD + n - 4) & 0x1fffffff
    words = [at for at in range(0, n - 4, 4) if struct.unpack_from('<I', d, at)[0] & 0x1fffffff == mark
             and struct.unpack_from('<I', d, at)[0] >> 29 in (0, 4, 5)]
    loads = []
    for at in range(0, n - 1, 2):
        op = struct.unpack_from('<H', d, at)[0]
        if op & 0xf000 == 0xd000 and ((LOAD + at + 4) & ~3) + 4 * (op & 255) - LOAD in words:
            loads.append('r%d' % ((op >> 8) & 15))
    z = n - 4
    while z > 0 and d[z - 1] == 0: z -= 1
    run = (((LOAD + z) + 31) & ~31) - LOAD
    t = today.get(c[i]['id'], {})
    rows.append(dict(id=c[i]['id'], title=c[i]['title'], region=c[i]['region'], tracks=c[i]['tracks'], bytes=n,
                     marker='%08x' % (mark | 0x80000000), marker_words=len(words), loads=loads,
                     zero_run_from=run, zero_run_bytes=n - run, today=t.get('result'), today_log=t.get('log', [''])[-1]))
print('%-48s %-3s %6s %9s %8s %5s %-9s %9s %8s %-13s %s' % ('program', 'reg', 'tracks', 'bytes', 'marker', 'words',
      'loads', 'run from', 'run', 'today', "today's last log line"))
for r in rows:
    print('%-48s %-3s %6s %9d %8s %5d %-9s %9d %8d %-13s %s' % (r['id'][:48], r['region'], r['tracks'], r['bytes'],
          r['marker'], r['marker_words'], ','.join(r['loads']) or '-', r['zero_run_from'], r['zero_run_bytes'],
          r['today'], r['today_log']))
print('programs ending in the marker:', len(rows))
print('one word naming the marker, loaded only into r15:', sum(r['marker_words'] == 1 and set(r['loads']) == {'r15'} for r in rows))
print('today:', dict(collections.Counter(r['today'] for r in rows)))
for k in ('4+', '1-3', 'short'):
    print('tracks %-5s' % k, dict(collections.Counter(r['today'] for r in rows if r['tracks'] == k)))
