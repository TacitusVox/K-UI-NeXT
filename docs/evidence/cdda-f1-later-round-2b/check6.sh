#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 2b, check 6's second part (docs/cdda-f1-later-round-2b-spec.md 5: "round 3's stage426_end.sh
# at the base's stage end and the new one"): A1's check6.sh with the ends 8CED8188 (A1's) and the new reader's
# NEW_END. K-UI's records of the 426 written by TREE (the delivered commit; this round's K-UI switch and withdraw
# value 1) for the new reader's actual file, through round 1's stage_check.c built in TREE with the reader's stage
# switches (this round's added), with the start-up model's stack pointer at the heap call for the five late programs
# and the three of this round (step 0's stacks). Every record must give the same answers at both ends.
# usage: B2_CORPUS=... check6.sh TREE NEW_READER.kui NEW_END OUTDIR
set -e
H=$(cd "$(dirname "$0")" && pwd); EV=$(git -C "$H" rev-parse --show-toplevel)/docs/evidence
T=$(readlink -f "$1"); M=$(readlink -f "$2"); NE=$3; O=$(readlink -f "$4")
R2="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1"
F2="-DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1"
LR="-DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1"
HD="-DKUI_NATIVE_HEAP_RESTART_DIRECT=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED=1"
RX="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_DISC_CHECK_PASS=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT=1"
NAMED=425:8c00f3ec,1284:8c00f3e0,1285:8c00f3e0,206:8c00f330,207:8c00f330,1018:8c00f2e0,1019:8c00f2e8,169:8c00f3cc
for end in 8CED8188 $NE; do
  SDP=1 K_DEF="$R2 $F2 $LR $HD" R_BASE_EXTRA="$RX" R_EXTRA="$RX" NAMED=$NAMED \
    bash "$EV/cdda-f1-later-round-1b-step0/stage_f2b.sh" "$T" "$T" "$T" "$M" $end "$O/check6-stage-$end" \
    > "$O/check6-stage-$end.txt" 2>&1
done
python3 -I - "$O/check6-stage-8CED8188.jsonl" "$O/check6-stage-$NE.jsonl" $NE <<'PY'
import json, sys
a = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[1])}
b = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[2])}
assert a.keys() == b.keys()
same = [i for i in a if a[i]['record'] == b[i]['record'] and a[i]['proto'] == b[i]['proto']]
print('records %d; the same record and the same stage answers at 8CED8188 and %s: %d; differ: %d'
      % (len(a), sys.argv[3], len(same), len(a) - len(same)))
for i in sorted(set(a) - set(same)):
    print(' ', i, '\n    8CED8188', json.dumps(a[i]['proto'], sort_keys=True), '\n    ' + sys.argv[3], json.dumps(b[i]['proto'], sort_keys=True))
for k in ('replay', 'release_head', 'coherence', 'placed'):
    print('at %s, %s true: %d' % (sys.argv[3], k, sum(bool(r['proto'].get(k)) for r in b.values())))
PY
