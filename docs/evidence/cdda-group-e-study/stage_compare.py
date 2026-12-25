# SPDX-License-Identifier: GPL-3.0-only
# Group E round 1 step 0: the stage's answers for each K-UI record (stage_f2b.sh's OUT.jsonl), A1's check 7 at
# 8CED8188 against this step's prototype K-UI with the same reader. Ids and counts only.
# usage: python3 -I stage_compare.py A1_CHECK7.jsonl STEP0.jsonl
import json, sys
a = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[1])}
b = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[2])}
print('A1 check 7 at 8CED8188: %d records; step 0 (round 1 prototype K-UI, the same reader): %d records' % (len(a), len(b)))
common = set(a) & set(b)
same = [i for i in common if a[i]['record'] == b[i]['record'] and a[i]['proto'] == b[i]['proto']]
print('in both: %d; the same record and the same stage answers: %d' % (len(common), len(same)))
print('only in step 0:', ' '.join(sorted(set(b) - set(a))) or '-')
print('only in A1 check 7:', ' '.join(sorted(set(a) - set(b))) or '-')
for i in sorted(common - set(same)):
    print('differs:', i)
