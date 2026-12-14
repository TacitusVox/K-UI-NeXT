#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""lows.py: the pd 1.07 round 4 spec's low-memory lines (3.8) from the step-0 model's JSON outputs: per run,
where it ended, the writes into the stage's window and the reader's low memory before the heap call, the
writes into the reader's low memory after it (address ranges only, as the model reports them), and the top
watch from the run's .err file beside it: accesses to the pool's last unit past RAM and to the first 32 bytes
of RAM, with the first program counter and step.
usage: python3 -I lows.py RUN.json..."""
import json, os, sys
span = lambda r: 'none' if r == ['ffffffff', '00000000'] else '%s to %s' % tuple(r)
for path in sys.argv[1:]:
    j = json.load(open(path)); h = j['hits'][0] if j.get('hits') else {}
    print('%s: end "%s" at %s, step %s; before the call: stage window %s, reader low %s, other low %s; '
          'after the call: reader low %s' % (os.path.basename(path)[:-5], j['end'], j['pc'], j['steps'],
                                             span(h.get('stage_writes')), span(h.get('reader_low_writes')),
                                             span(h.get('low_writes')), span(j['reader_low_writes_after_first_hit'])))
    err = path[:-5] + '.err'
    for line in open(err) if os.path.exists(err) else ():
        if line.startswith('{"top_watch"'):
            print('    top watch: ' + '; '.join('%s %d%s' % (w['what'], w['n'], ' (first pc %s, step %d)' % (
                w['first_pc'], w['first_step']) if w['n'] else '') for w in json.loads(line)['top_watch']))
