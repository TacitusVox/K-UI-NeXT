#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""calls.py: calls-run.sh's summary. Per program and run (base, seeds 1 to 6): each entry of syMalloc 1.01's
initializer with R4, R5, PR and SP, whether any of them carries the model's mark (a value it does not
know), the marked branches before it, writes into the stage's window or the reader's low memory before it,
and the stores to an address made from a marked value. Then whether the base run and the six seeds agree.
Addresses and counts only.
usage: python3 -I calls.py OUT"""
import json, os, sys
out = sys.argv[1]
span = lambda r: 'none' if r == ['ffffffff', '00000000'] else '%s to %s' % tuple(r)
for prog in ('502', '753'):
    print('== %s' % prog)
    calls = set()
    for s in [''] + ['-seed%d' % k for k in range(1, 7)]:
        j = json.load(open(os.path.join(out, '%s-call%s.json' % (prog, s))))
        hits = j['hits']
        for h in hits:
            calls.add((h['at'], h['r4'], h['r5'], h['pr'], h['sp']))
            print('  %-6s entry %s at step %d: R4 %s R5 %s PR %s SP %s; marked R4/R5/PR/SP %d/%d/%d/%d; '
                  'marked branches %d; before it: stage window %s, reader low %s; marked-address stores %d '
                  '(%d to RAM, first %s)' % (
                      s[1:] or 'base', h['at'], h['steps'], h['r4'], h['r5'], h['pr'], h['sp'], h['m4'], h['m5'],
                      h['mpr'], h['msp'], h['marked_branches'], span(h['stage_writes']),
                      span(h['reader_low_writes']), h['marked_address_stores'], h['marked_address_stores_to_ram'],
                      h['first_marked_address_store']))
        print('         entries %d; run ends: %s at step %d' % (len(hits), j['end'], j['steps']))
    print('  the same call in all seven runs: %s' % ('yes' if len(calls) == 1 else 'NO: %s' % sorted(calls)))
