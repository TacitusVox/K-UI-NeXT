# SPDX-License-Identifier: GPL-3.0-only
"""summ.py: the short lines of each round 3 spec model run (no trace lines).
usage: python3 -I summ.py <out folder> <run name> [...]"""
import json, os, sys
out = sys.argv[1]
for name in sys.argv[2:]:
    main = json.load(open(os.path.join(out, name + '.json')))
    events, tail, top = [], None, None
    for line in open(os.path.join(out, name + '.err')):
        if not line.startswith('{'):
            continue
        rec = json.loads(line)
        if 'lease_calls' in rec:
            a, b, _ = rec['lease_calls']
            events.append((rec['at_step'], "stage's three calls: placeholder -> %s, lease -> %s, then release %s" % (a, b, a)))
        elif 'alloc_log' in rec:
            for e in rec['alloc_log']:
                if e['kind'] == 'allocate':
                    events.append((e['step'], 'allocate %s from %s -> %s' % (e['r4'], e['caller'], e['r0'])))
                elif e['r4'] != '00000000':
                    events.append((e['step'], 'release  %s from %s' % (e['r4'], e['caller'])))
            tail = rec
        elif 'fs_open' in rec:
            events.append((rec['step'], 'open %s (%s bytes)' % (rec['fs_open'], rec['bytes'])))
        elif 'top_watch' in rec:
            top = rec['top_watch']
    print('== ' + name)
    first = main['hits'][0] if main.get('hits') else None
    if first:
        print('  pool initializer %s: R4 %s R5 %s returns to %s, sp %s (step %s)' % (first['at'], first['r4'], first['r5'], first['pr'], first['sp'], first['steps']))
    else:
        print('  pool initializer not reached')
    for step, text in sorted(events, key=lambda e: e[0]):
        print('  ' + text)
    if tail:
        n = sum(1 for e in tail['alloc_log'] if e['kind'] == 'allocate')
        nulls = sum(1 for e in tail['alloc_log'] if e['kind'] == 'release' and e['r4'] == '00000000')
        print('  allocator entries %d (logged %d), allocations %d, releases of 0 %d, jumps %s' % (tail['entries'], len(tail['alloc_log']), n, nulls, tail.get('jumps', [])[:4]))
    if top:
        print('  top unit: ' + '; '.join('%s %d%s' % (t['what'], t['n'], (' (first %s step %d, last %s step %d)' % (t['first_pc'], t['first_step'], t['last_pc'], t['last_step'])) if t['n'] else '') for t in top))
    print('  end: %s at %s, step %s' % (main['end'], main['pc'], main['steps']))
