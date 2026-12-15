# SPDX-License-Identifier: GPL-3.0-only
"""S2 spec, step 0: the two-launch runs (s23_run.sh, docs/evidence/cdda-s3-zero-tail-store-spec/) of the base tree and
the S2 prototype on the 426. Every field of both launches equal, apart from the SHA-256 bytes over the executable,
which may differ only on a zero-tail row; for those, the bytes saved. usage: compare_s2.py BASE.jsonl S2.jsonl"""
import json, sys
load = lambda p: {r['id']: r for r in map(json.loads, open(p))}
B, N = load(sys.argv[1]), load(sys.argv[2])
assert sorted(B) == sorted(N) and len(B) == 426
zt = sorted(i for i in B if any('reviewed zero tail' in l for l in B[i]['first']['lines']))
other = 0; bad = []
for i in sorted(B):
    for t in ('first', 'repeat'):
        b, n = dict(B[i][t]), dict(N[i][t])
        sb, sn = b.pop('sha_bytes'), n.pop('sha_bytes')
        if b != n: bad.append((i, t, 'fields'))
        if i not in zt and sb != sn: bad.append((i, t, 'sha bytes'))
    if i not in zt: other += 1
print('programs 426; zero-tail rows (the line "reviewed zero tail") %d; other %d' % (len(zt), other))
print('differences other than a zero-tail row\'s SHA-256 bytes: %d %s' % (len(bad), bad[:5]))
for i in zt:
    b, n = B[i]['first'], N[i]['first']
    whole = B[i]['bytes']; named = b['named']
    print('%-44s whole %9d prefix %9d (%%64 %2d, %%65536 %5d): SHA-256 bytes %9d -> %9d, %d fewer (%s); both launches alike: %s'
          % (i, whole, named, named % 64, named % 65536, b['sha_bytes'], n['sha_bytes'], b['sha_bytes'] - n['sha_bytes'],
             'the prefix less its last part past a 64 KiB mark' if b['sha_bytes'] - n['sha_bytes'] == named - named % 65536 else 'OTHER',
             B[i]['repeat']['sha_bytes'] == b['sha_bytes'] and N[i]['repeat']['sha_bytes'] == n['sha_bytes']))
