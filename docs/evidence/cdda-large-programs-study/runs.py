# SPDX-License-Identifier: GPL-3.0-only
"""One model run's allocator log, disc opens and end (addresses, sizes and file names only).
usage: python3 -I runs.py RUN.json RUN.err [MAX]"""
import json, sys
mx = int(sys.argv[3]) if len(sys.argv) > 3 else 80
fs = []; al = []
for l in open(sys.argv[2], errors='replace'):
    if not l.startswith('{'): continue
    try: d = json.loads(l)
    except Exception: continue
    if 'fs_open' in d: fs.append((d['step'], 'open %s (%d bytes) from %s' % (d['fs_open'], d['bytes'], d['caller'])))
    elif 'fs_read' in d: fs.append((d['step'], 'read %d sectors to %s from %s' % (d['fs_read'], d['buffer'], d['caller'])))
    elif 'lease_calls' in d: fs.append((d['at_step'], 'lease calls: placeholder -> %s, lease -> %s' % tuple(d['lease_calls'][:2])))
    elif 'alloc_log' in d:
        for e in d['alloc_log']:
            t = '%s %s from %s' % (e['kind'], e['r4'], e['caller'])
            al.append((e['step'], t + (' -> %s' % e['r0'] if e['kind'] == 'allocate' else '')))
# The allocator hands out from the top of the pool, so the lowest block it returned, less the
# pool's bottom (the end of the reader's lease when there is one), is what was left at the worst.
bottom = low = None; asked = 0
for s, t in sorted(al, key=lambda x: x[0]):
    w = t.split()
    if w[0] == 'release' and bottom is None: bottom = int(w[1], 16)
lease = next((int(t.rsplit(' ', 1)[1], 16) for s, t in fs if t.startswith('lease calls')), None)
start = next((s for s, t in fs if t.startswith('lease calls')), -1)
for s, t in sorted(al, key=lambda x: x[0]):
    w = t.split()
    if w[0] != 'allocate' : continue
    r = int(w[-1], 16)
    if r == lease: bottom = r + int(w[1], 16)
    if s <= start and lease: continue
    if r == 0: print('REFUSED: allocate %d bytes from %s at step %d' % (int(w[1], 16), w[3], s))
    elif r != lease and (low is None or r < low): low, asked = r, int(w[1], 16)
last = None; n = 0; shown = 0
for s, t in sorted(fs + al, key=lambda x: x[0]):
    if t == last: n += 1; continue
    if n: print('   (the same %d more times)' % n)
    n = 0; last = t; shown += 1
    if shown <= mx: print('%12d  %s' % (s, t))
if n: print('   (the same %d more times)' % n)
o = json.loads(open(sys.argv[1]).read().strip().splitlines()[-1])
print('end: %s at %s after %d steps, firmware calls %d, unknown %d' % (o['end'], o['pc'], o['steps'], o['firmware_calls'], o['unknown']))
h = (o.get('hits') or [None])[0]
none = lambda w: 'none' if w[0] == 'ffffffff' else '%s-%s' % tuple(w)
if h: print('at the heap start: stack %s; written before it: reader stage 8CE00000-8CEFFFFF %s, reader low area 8C004000-8C007FFF %s'
            % (h['sp'], none(h['stage_writes']), none(h['reader_low_writes'])))
if low and bottom: print('lowest block %08x (%d bytes asked); %d bytes were left under it' % (low, asked, low - 0x20 - bottom))
