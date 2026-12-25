#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""CD music study of cause 2 (4 Wheel Thunder): one line for each start-up model run, from the model's two outputs.
usage: model_lines.py NAME ERR OUT"""
import json, sys
hit = lease = rng = tb = None; blocks = []
for line in open(sys.argv[2]):
    try: j = json.loads(line)
    except ValueError: continue
    if 'hit' in j and hit is None: hit = j
    if 'lease_calls' in j: lease = j
    if 'range' in j: rng = j
    if 'console_branches' in j: tb = [int(x.split()[0], 16) for x in j['console_branches']]
    if 'alloc_log' in j: blocks = [(a['r4'].lstrip('0'), a['r0'], a['caller']) for a in j['alloc_log'] if a['kind'] == 'allocate']
out = [sys.argv[1], 'at %s after %d steps' % (hit['hit'], hit['steps'])]
if hit['hit'] in ('8c0b8170', '8c0b80b0'):   # the heap's initializer: its arguments, and what start-up wrote until then
    h = next(j for j in map(json.loads, (l for l in open(sys.argv[3]) if l.startswith('{'))) if 'hits' in j)['hits'][0]
    none = lambda k: 'none' if h[k][0] == 'ffffffff' else '-'.join(h[k])
    out.append('pool %s + %s, return %s, stack %s' % (h['r4'], h['r5'], h['pr'], h['sp']))
    out.append("writes until then where the reader's loader stands (8CE00000 up): %s; in the reader's low memory: %s" % (none('stage_writes'), none('reader_low_writes')))
elif hit['r5'] != '00000000': out.append('receive buffer %s, send buffer %s' % (hit['r5'], hit['r6']))
if lease: out.append('placeholder %s, reader memory %s' % tuple(lease['lease_calls'][:2]))
game = [b for b in blocks if b[2] != '8c015d86'][:4]
if game: out.append('the game\'s first blocks ' + ', '.join('%s at %s' % b[:2] for b in game))
if rng: out.append('%s: %d reads, %d writes' % (rng['range'], rng['reads'], rng['writes']))
if tb is not None: out.append('branches on console answers before the call: %d places, the lowest %08x' % (len(tb), min(tb)))
print(' | '.join(out))
