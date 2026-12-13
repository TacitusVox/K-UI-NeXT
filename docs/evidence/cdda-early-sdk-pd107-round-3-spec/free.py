#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""free.py: round 3's arithmetic on the model runs (addresses, sizes and counts only; no game bytes).

usage: python3 -I free.py <out folder> <run name> [...]

For each run: the pool syMalloc 1.01 makes from the call (block header at R4 + 32, R5 bytes, so it ends at
R4 + 32 + R5), the blocks live after the last request the model reached (an allocation takes
((size + 31) >> 5) + 1 units of 32 bytes, header included; a release of a live payload gives its units back;
the initializer's own release of the begin block is not a live block), the free bytes left, and for each
allocation whose requested bytes end above 8CFFF000 where they end against the end of main RAM (8D000000).
The run's writes to the stage window before the heap call and to the SCI reader's low resident are the
model's own fields (stage_writes, reader_low_writes, reader_low_writes_after_first_hit)."""
import json, os, sys

RAM_END = 0x8D000000
out = sys.argv[1]
for name in sys.argv[2:]:
    main = json.load(open(os.path.join(out, name + '.json')))
    hit = main['hits'][0]
    r4, r5 = int(hit['r4'], 16), int(hit['r5'], 16)
    log = []
    for line in open(os.path.join(out, name + '.err')):
        if line.startswith('{"alloc_log'):
            log = json.loads(line)['alloc_log']
    live = {}
    top = []
    for e in log:
        if e['kind'] == 'allocate':
            size, got = int(e['r4'], 16), int(e['r0'], 16)
            units = ((size + 31) >> 5) + 1
            live[got] = units
            end = got + size
            if end > RAM_END - 0x1000:
                top.append('%s bytes from %s: header %08x, requested bytes end %08x (%+d against 8D000000), block ends %08x'
                           % (e['r4'], e['caller'], got - 32, end, end - RAM_END, got - 32 + units * 32))
        elif e['kind'] == 'release':
            live.pop(int(e['r4'], 16), None)
    used = sum(u * 32 for u in live.values())
    print('== %s' % name)
    print('  call: R4 %08x R5 %08x (R4+R5 %08x); 1.01 pool: header %08x, ends %08x (%+d against 8D000000)'
          % (r4, r5, r4 + r5, r4 + 32, r4 + 32 + r5, r4 + 32 + r5 - RAM_END))
    for t in top:
        print('  top: ' + t)
    print('  after %d logged entries: %d live blocks, %d bytes in them, %d bytes free of %d'
          % (len(log), len(live), used, r5 - used, r5))
    print('  writes before the heap call to 0CE00000..0CFF0000: %s; to 0C004000..0C008000: %s; after it: %s'
          % (('none' if hit['stage_writes'][0] == 'ffffffff' else '-'.join(hit['stage_writes'])),
             ('none' if hit['reader_low_writes'][0] == 'ffffffff' else '-'.join(hit['reader_low_writes'])),
             ('none' if main['reader_low_writes_after_first_hit'][0] == 'ffffffff' else '-'.join(main['reader_low_writes_after_first_hit']))))
