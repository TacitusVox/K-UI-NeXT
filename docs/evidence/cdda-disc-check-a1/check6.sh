#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Fix A1, check 7's second part (docs/cdda-disc-check-a1-spec.md 6: "If the stage end moves from 8CED8148, round 3's
# check6.sh at both ends"): round 3's check6.sh with the ends 8CED8148 and the new reader's NEW_END. K-UI's records of
# the 426 written by TREE (commit 2; its K-UI sources are 24e67e824a4c's) for the new reader's actual file, through
# round 1's stage_check.c built in TREE with the reader's stage switches (A1's switch added; the check's sources do
# not include the changed stage loop), with the start-up model's stack pointer at the heap call for the five late
# programs. Every record must give the same answers at both ends.
# usage: B2_CORPUS=... check6.sh TREE NEW_READER.kui NEW_END OUTDIR
set -e
H=$(cd "$(dirname "$0")" && pwd); EV=$(git -C "$H" rev-parse --show-toplevel)/docs/evidence
T=$(readlink -f "$1"); M=$(readlink -f "$2"); NE=$3; O=$(readlink -f "$4")
R2="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1"
F2="-DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1"
LR="-DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1"
RX="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_DISC_CHECK_PASS=1"
NAMED=425:8c00f3ec,1284:8c00f3e0,1285:8c00f3e0,206:8c00f330,207:8c00f330
for end in 8CED8148 $NE; do
  SDP=1 K_DEF="$R2 $F2 $LR" R_BASE_EXTRA="$RX" R_EXTRA="$RX" NAMED=$NAMED \
    bash "$EV/cdda-f1-later-round-1b-step0/stage_f2b.sh" "$T" "$T" "$T" "$M" $end "$O/check6-stage-$end" \
    > "$O/check6-stage-$end.txt" 2>&1
done
python3 -I - "$O/check6-stage-8CED8148.jsonl" "$O/check6-stage-$NE.jsonl" $NE <<'PY'
import json, sys
a = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[1])}
b = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[2])}
assert a.keys() == b.keys()
same = [i for i in a if a[i]['record'] == b[i]['record'] and a[i]['proto'] == b[i]['proto']]
print('records %d; the same record and the same stage answers at 8CED8148 and %s: %d; differ: %d'
      % (len(a), sys.argv[3], len(same), len(a) - len(same)))
for i in sorted(set(a) - set(same)):
    print(' ', i, '\n    8CED8148', json.dumps(a[i]['proto'], sort_keys=True), '\n    ' + sys.argv[3], json.dumps(b[i]['proto'], sort_keys=True))
for k in ('replay', 'release_head', 'coherence', 'placed'):
    print('at %s, %s true: %d' % (sys.argv[3], k, sum(bool(r['proto'].get(k)) for r in b.values())))
PY
