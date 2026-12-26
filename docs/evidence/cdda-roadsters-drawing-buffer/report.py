# SPDX-License-Identifier: GPL-3.0-only
"""One run's line. usage: report.py NAME (reads NAME.err, NAME.ta)"""
import json, sys
n = sys.argv[1]; err = [l for l in open(n + '.err') if l.startswith('{')]
h = [json.loads(l) for l in err if l.startswith('{"screens"')][0]; w = [json.loads(l) for l in err if l.startswith('{"writer"')]
ta = [json.loads(l) for l in open(n + '.ta')]; lists = {}; s = [x['screen'] for x in ta if 'list_transfer' in x]
for x in ta:
    if 'list_transfer' in x: lists[x['list_transfer']] = max(lists.get(x['list_transfer'], 0), x['bytes'])
print(n); print('  screens %d, lists sent %d, vertices %d, frames drawn %d (%.1f a second from the first on)' % (h['screens'], h['list_transfers'], h['vertices'], h['renders'], 60 * h['renders'] / (h['screens'] - s[0])))
print('  lists at', ', '.join('%s (%d bytes at most)' % x for x in sorted(lists.items())))
if w: print('  WRITES INTO THE READER\'S MEMORY: %d, from %s to %s, by %s' % (sum(x['writes'] for x in w), min(x['low'] for x in w), max(x['high'] for x in w), ' '.join(x['writer'] for x in w)))
else: print('  writes into the reader\'s memory: none')
