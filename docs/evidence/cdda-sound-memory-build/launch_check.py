# SPDX-License-Identifier: GPL-3.0-only
"""The answer of launch_check.sh, from its folder of results.
usage: launch_check.py OUTDIR"""
import json
import sys
from pathlib import Path

# The records of ../cdda-sound-memory-games-study/results/launch-answers.txt.
WANT = {'1018': '8aed6e06', '1019': '4a8c7aa6', '131': 'b7593320', '571': 'e5b57fb8', '573': '98c55141'}
US = '573-T-9702N-HYDRO-THUNDER'
D = Path(sys.argv[1])
sm, std0, std1 = ({json.loads(line)['id']: json.loads(line) for line in (D / f'{n}.jsonl').open()} for n in ('sm', 'std0', 'std1'))
ok = len(sm) == 5 and len(std0) == len(std1) == 7
for i, d in sm.items():
    a, b = d['first'], d['repeat']
    print(f"reader sm: {i}: {a['result']}, again {b['result']}; record {a['record'][:16]}; {'; '.join(a['lines'])}")
    ok &= a['result'] == b['result'] == 'READY' and a['record'] == b['record'] and a['record'].startswith(WANT[i.split('-')[0]])
moved = [i for i in std0 if std0[i] != std1[i]]
for i in std0:
    print(f"everyday reader: {i}: {std0[i]['first']['result']} -> {std1[i]['first']['result']}; {'an answer moved' if i in moved else 'every field as before'}")
ok &= moved == [US] and std0[US]['first']['result'] != 'READY'
print('PASS' if ok else 'FAIL')
sys.exit(not ok)
