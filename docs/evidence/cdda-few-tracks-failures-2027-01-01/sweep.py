#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Each program's own start on the PC model, with and without the CD music reader's 0x47000 bytes.

usage: GAMES=DIR[:DIR..] RECORDS=DIR[:DIR..] sweep.py MODEL INSTRUCTIONS ID [ID ..]
GAMES holds the unpacked programs as ID-NAME/ (1ST_READ.BIN, IP.BIN, startup-info.json); RECORDS the .nvr records of
K-UI's launch check as ID-NAME/*. Their words 177, 178, 188, 189 and 190 are the pool's allocate and release, the
address after its initializer call, and the pool's address and size.
For each run it prints the last file, the screens and frames, every request that got nothing, the disc reads outside
main memory, what the pool would have left beside the reader at the highest point (less than nothing: the program fills
it, or asks first how much is free), and who writes into the reader's range.
The .disc files are written first and one after another: two runs must never write the same one.
EMU_RANGE needs physical addresses (0c......); with 8c...... it counts nothing."""
import glob, json, os, struct, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

MODEL, STEPS, IDS = os.path.abspath(sys.argv[1]), sys.argv[2], sys.argv[3:]
LEASE = 0x47000


def find(var, pattern):
    return [f for d in os.environ[var].split(':') for f in glob.glob(os.path.join(d, pattern))][0]


def disc(i):
    d = find('GAMES', i + '-*')
    info = json.load(open(d + '/startup-info.json'))
    with open(i + '.disc', 'w') as o:
        for t in info['tracks']:
            print('track', t['number'], t['start_lba'], file=o)
        for f in info['inventory']:
            if not f.get('flags', 0) & 2:       # directories are built by the model
                p = os.path.abspath(os.path.join(d, f['path']))
                print(f['path'], f['lba'], f['bytes'], p if os.path.exists(p) else '', file=o)


def rows(name, key):
    for line in open(name):
        try:
            x = json.loads(line)
        except ValueError:
            continue
        if isinstance(x, dict) and key in x:
            yield x


def run(job):
    i, lease = job
    d = find('GAMES', i + '-*')
    b = open(find('RECORDS', i + '-*/*'), 'rb').read()
    w = struct.unpack('<%dI' % (len(b) // 4), b[:len(b) // 4 * 4])
    allocate, release, after, pool, size = w[177], w[178], w[188], w[189], w[190]
    n, low = 'y%s%s' % (i, 'L' if lease else 'N'), (pool & 0x1fffffff) + 0x40
    e = dict(os.environ, EMU_DISC=i + '.disc', EMU_GDLOG=n + '.gd', EMU_ALLOCLOG='%x,%x' % (allocate, release),
             EMU_TRACE='1', EMU_SND='12418:c,f8:43455845', EMU_RANGE='%x,%x' % (low, low + LEASE - 0x40))
    if lease:
        e['EMU_LEASE'] = '%x,%x,%x,%x,%x' % (after, allocate, release, size - LEASE - 0x40, LEASE)
    subprocess.run([MODEL, d + '/IP.BIN', d + '/1ST_READ.BIN', STEPS, '8c000000', STEPS], env=e,
                   stdout=open(n + '.out', 'w'), stderr=open(n + '.err', 'w'), timeout=560)
    log = next(rows(n + '.err', 'alloc_log'))
    live, peak = {}, 0
    for a in log['alloc_log']:
        if a['kind'] == 'allocate' and int(a['r0'], 16):
            live[a['r0']] = (int(a['r4'], 16) + 63) & ~31
            peak = max(peak, sum(live.values()))
        elif a['kind'] != 'allocate':
            live.pop(a['r4'], None)
    nothing = [(a['r4'], a['caller']) for a in log['alloc_log'] if a['kind'] == 'allocate' and not int(a['r0'], 16)]
    reads = [x for x in rows(n + '.gd', 'command') if x['command'] in (16, 17) and 'p' in x]
    refused = [(x['file'], x['p'][1], x['p'][2]) for x in reads if int(x['p'][2], 16) >> 24 not in (0xc, 0x8c, 0xac)]
    seen = next(rows(n + '.err', 'screens'), {})
    writers = [(x['writer'], x['low'], x['high']) for x in rows(n + '.err', 'writer')]
    return ' | '.join(['%s %s' % (os.path.basename(d)[:32], 'beside the reader' if lease else 'alone'),
                       'last file %s' % (reads[-1].get('file') if reads else None),
                       'screens %s frames %s' % (seen.get('screens'), seen.get('renders')),
                       'got nothing %s' % nothing, 'refused %s' % refused,
                       'pool %d' % size + ('' if lease else ', %d left beside the reader' % (size - peak - LEASE - 0x40)),
                       'writers %d %s' % (len(writers), writers[:4]), 'end %s %s' % (log['end'], log['pc'])])


for i in IDS:
    disc(i)
with ThreadPoolExecutor(4) as pool:
    for r in pool.map(run, [(i, lease) for i in IDS for lease in (1, 0)]):
        print(r, flush=True)
