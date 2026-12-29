# SPDX-License-Identifier: GPL-3.0-only
"""startup_blocks.py EMU_OUT EMU_ERR (second reader): the emulator's allocator log in plain lines: each request of the
program to its memory pool from the pool's start on, with its size, its place and its caller. No program bytes."""
import json, sys

out = [json.loads(l) for l in open(sys.argv[1]) if l.startswith('{')]
err = [json.loads(l) for l in open(sys.argv[2]) if l.startswith('{')]
start = next(d for d in out + err if d.get('hit') == '8c010080')
log = next(d for d in out + err if 'alloc_log' in d)
print('pool start asked for at step %d: %d bytes in all' % (start['steps'], int(start['r5'], 16)))
kept = {}
for e in log['alloc_log']:
    place = e['r0'] if e['kind'] == 'allocate' else e['r4']
    if e['kind'] == 'allocate':
        kept[place] = int(e['r4'], 16)
        print('%9d bytes at %s for the caller at %s' % (kept[place], place.upper(), e['caller'].upper()))
    else:
        print('%9s given back: %s' % ('', place.upper() if place in kept else 'the whole pool, at its start'))
        kept.pop(place, None)
print('still held after %d more steps: %d blocks' % (log['steps'] - start['steps'], len(kept)))
