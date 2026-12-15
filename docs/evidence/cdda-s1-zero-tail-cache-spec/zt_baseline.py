# SPDX-License-Identifier: GPL-3.0-only
# S1 spec (docs/cdda-s1-zero-tail-cache-spec.md, 5): the baseline the build must reproduce. From fix A1's check 7
# output (docs/evidence/cdda-disc-check-a1/outputs/check7-stage-8CED8188.jsonl: K-UI 24e67e824a4c's records of the
# 195 READY programs for 75805fbde542's actual file, through round 1's stage_check.c with the reader's stage switches,
# at its stage end 8CED8188), count the records whose prefix the stage takes as a zero tail, and those where the
# stage calls the zero-tail check at all (a record naming fewer bytes than the whole file, extent = source).
# usage: python3 -I zt_baseline.py <check7-stage-8CED8188.jsonl>
import json, sys
rows = [json.loads(l) for l in open(sys.argv[1])]
print('records %d (READY on the CD music route)' % len(rows))
for side in ('base', 'proto'):
    zt = [r for r in rows if r[side]['zero_tail']]
    print('%s stage: zero_tail true %d; source > executable %d; replay true %d' % (side, len(zt),
          sum(r[side]['source'] > r[side].get('executable', r[side]['extent']) for r in rows),
          sum(r[side]['replay'] for r in rows)))
for r in rows:
    a = r['proto']
    if a['zero_tail'] or r['base']['zero_tail']:
        print('  %s source %d extent %d zero_tail %s replay %s heap %s exit %s pool %s' % (
            r['id'], a['source'], a['extent'], a['zero_tail'], a['replay'], a['heap'], a['exit'], a['pool']))
print('base and proto equal in every record: %s' % all(r['base'] == r['proto'] for r in rows))
