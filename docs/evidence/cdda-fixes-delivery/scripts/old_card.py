# SPDX-License-Identifier: GPL-3.0-only
"""Launches on a card with the records an earlier K-UI left (PRELOAD), against launches on a fresh card.
usage: old_card.py FRESH.jsonl OLDCARD.jsonl"""
import json
import sys
b, a = ({(r['id'], r['room']): r for r in map(json.loads, open(f))} for f in sys.argv[1:3])
n = bad = 0
for k, v in a.items():
    w = b[k]
    same = all(v[t]['result'] == w[t]['result'] and v[t].get('record') == w[t].get('record') for t in ('first', 'repeat'))
    bad += not same
    if v['preloaded'] and k[1] == '7704576':
        n += 1
        print(k[0][:34], 'reader', v['reader'] + ':', v['first']['result'] + ',', 'old record used,' if v['first']['hit'] else 'old record not used,',
              'same answer and record as on a fresh card' if same else 'DIFFERENT')
print(n, 'discs with an old record on the card;', bad, 'differ')
