#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""counts.py TREE ALL.tsv LAYOUT_STEPS.txt RECORDS.txt > outputs/counts.txt
Over all 426 programs: which of the controller library's two upper start-up wrappers each program names, the driver family
K-UI finds, and the library builds, so that each of the study's two rows can be seen to be the only one of its kind.
ALL.tsv: ID<TAB>PATH. LAYOUT_STEPS.txt: `h/layout_steps < ALL.tsv`, RECORDS.txt: `h/records 37ff < ALL.tsv` (build.sh).
Counts, ids and addresses only."""
import collections
import re
import struct
import sys

src = open(sys.argv[1] + '/src/core/vmu_native_layout.c').read()


def table(function):
    m = re.search(r'static const struct witness upper\[\]=\{(.*?)\};', src[src.index(function):], re.S)
    return [(int(a), int(w, 16)) for a, w in re.findall(r'\{(\d+),(0x[0-9a-f]+)\}', m.group(1))]


KINDS = {'one buffer': table('static bool uniform_from_bound('), 'array': table('static bool variable_from_bound(')}


def named(d, t):
    """(is the wrapper there, does a word or a direct branch name it)"""
    head, there, i = struct.pack('<9H', *[w for _, w in t[:9]]), False, 0
    while (i := d.find(head, i)) >= 0:
        if not i & 1 and i + t[-1][0] + 2 <= len(d) and all(struct.unpack_from('<H', d, i + o)[0] == w for o, w in t):
            there = True
            for top in (0x80000000, 0xA0000000, 0):
                v, j = struct.pack('<I', 0x0C010000 + i | top), -1
                while (j := d.find(v, j + 1)) >= 0:
                    if not j & 3:
                        return True, True
            for j in range(max(0, i - 4100), min(len(d) - 1, i + 4100), 2):
                w = struct.unpack_from('<H', d, j)[0]
                if w & 0xE000 == 0xA000 and j + 4 + 2 * ((w & 0xFFF) - (0x1000 if w & 0x800 else 0)) == i:
                    return True, True
        i += 1
    return there, False


family = dict(re.findall(r'^(\d+): driver answer -?\d+ family (\d+) ', open(sys.argv[3]).read(), re.M))
rows, builds = {}, collections.defaultdict(list)
for line in open(sys.argv[2]):
    i, path = line.rstrip('\n').split('\t')
    d = open(path, 'rb').read()
    rows[i] = {k: named(d, t) for k, t in KINDS.items()}
    for m in set(re.findall(rb'(?<![A-Za-z])(pd|kd) Ver ([0-9.]+) Build:([A-Z][a-z]{2} +[0-9]+ [0-9]{4})', d)):
        builds[' '.join(x.decode() for x in m)].append(i)
print(len(rows), 'programs. Who names which wrapper:')
answer = lambda r: ('both' if r['one buffer'][1] and r['array'][1] else 'only the one-buffer wrapper' if r['one buffer'][1]
                    else 'only the array wrapper' if r['array'][1] else 'neither (or has no such wrapper)')
for k, n in collections.Counter(answer(r) for r in rows.values()).most_common():
    print('  %3d %s' % (n, k))
only = [i for i, r in rows.items() if answer(r) == 'only the array wrapper']
print('only the array wrapper, with the driver family: ' + ', '.join('%s (family %s)' % (i, family.get(i, '?')) for i in only))
print('of the %d programs with the early server (family 2): %s' % (
    sum(f == '2' for f in family.values()),
    ', '.join('%d name %s' % (n, k) for k, n in collections.Counter(answer(rows[i]) for i, f in family.items() if f == '2').most_common())))
for k in ('kd 1.47 Jun 28 1999', 'pd 1.50 Jun 17 1999', 'pd 1.46 Mar 03 1999'):
    v = builds.get(k, [])
    print('library build %s: %d programs%s' % (k, len(v), ' (' + ' '.join(v) + ')' if len(v) < 10 else ''))
early = {i for i, f in family.items() if f == '2'}
pd150 = {i for k, v in builds.items() if k.startswith('pd 1.50') for i in v}
print('early server under a pd 1.50 library: ' + ' '.join(sorted(early & pd150, key=int)))

# The forms K-UI's launch record gives each program: controller driver, pool start, exits (records.c's text for all 426)
forms, now = {}, None
for line in open(sys.argv[4]):
    m = re.match(r'(\d+) size ', line)
    if m:
        now = m.group(1)
        forms[now] = []
    m = re.match(r'  (?:driver|heap|exits) family (\d+)', line)
    if m:
        forms[now].append(m.group(1))
for i in ('714', '1108'):
    same = [j for j, f in forms.items() if j != i and f == forms[i]]
    print('%s: driver family %s, pool family %s, exits family %s: %d other programs with all three%s'
          % (i, *forms[i], len(same), ', KOF Dream Match 1999 (650, 651) among them' if {'650', '651'} <= set(same) else ''))
