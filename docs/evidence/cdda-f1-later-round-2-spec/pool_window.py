# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds, round 2 spec 3.12: over a 426 run's READY records, the highest pool begin and how many begin at or
above the stage's window (8CE00000). The stage's end moves within that window, so no record's lease placement can
depend on it unless a pool begins there. usage: python3 -I pool_window.py ROUTE426.jsonl"""
import json, sys
ready = [r for r in map(json.loads, open(sys.argv[1])) if r['result'] == 'READY']
pools = sorted(int(r['pool'], 16) for r in ready)
print('READY %d; highest pool begin %08X; pools beginning at or above 8CE00000: %d' % (
    len(ready), pools[-1], sum(p >= 0x8CE00000 for p in pools)))
