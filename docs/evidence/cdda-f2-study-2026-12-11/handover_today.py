#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-2 study: what K-UI's launch check says today for the hand-over discs, with the CD music reader.
Reads a stored run of the production launch check over the 426 startup programs (the JSON that
docs/evidence/cdda-groups-b-d-after-e1/run_all.py writes) and prints ids, sizes and group letters only.
usage: python3 -I handover_today.py RUN.json GROUPS_PY_DIR"""
import json, sys
sys.path.insert(0, sys.argv[2])
from groups import group
WANT = ['1389', '677', '1326', '1102', '336', '333', '302', '483', '274', '276', '279', '1421',
        '944', '945', '668', '1313', '484', '1388']
rows = json.load(open(sys.argv[1]))
WHY = {'A': 'admitted', 'B': 'refused: the exit check', 'C': 'refused: a pool rule', 'D': 'refused: driver or layout',
       'E': 'refused: heap, start-up call or release', 'F': 'refused: no SCI family'}
for k in sorted(rows, key=lambda s: int(s.split('-')[0])):
    if k.split('-')[0] not in WANT: continue
    r = rows[k]; g = r['gates']; grp = group(g)
    extra = [n for n in ('small', 'overlap', 'meets_stage') if g.get(n)]
    print('%-5s %-12s %-28s %8d  tracks %-5s  %s  %s%s' % (k.split('-')[0], r['product'], r['title'][:28], g['bytes'],
          r['tracks'], grp, WHY[grp], (' (' + ', '.join(extra) + ')') if extra else ''))
