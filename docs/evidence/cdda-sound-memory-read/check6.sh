#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The sound-memory read, check 6 (docs/cdda-sound-memory-read-spec.md 7: the stage's answers at the new end). Round
# 2b's check6.sh with the ends 8CED8588 (9d30e9155a1e's) and the new reader's NEW_END: K-UI's records of the 426
# written by K-UI fdec3387be2a's tree (KUI_TREE, its switches as round 2b's route E) for the new reader's actual file,
# through round 1's stage_check.c built in READER_TREE (this round's commit) with the reader's stage switches, with
# the start-up model's stack pointer at the heap call for round 2b's eight named programs. Every record must give the
# same answers at both ends.
# usage: B2_CORPUS=... check6.sh KUI_TREE READER_TREE NEW_READER.kui NEW_END OUTDIR
set -e
H=$(cd "$(dirname "$0")" && pwd); EV=$(git -C "$H" rev-parse --show-toplevel)/docs/evidence
KT=$(readlink -f "$1"); T=$(readlink -f "$2"); M=$(readlink -f "$3"); NE=$4; O=$(readlink -f "$5"); mkdir -p "$O"
R2="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1"
F2="-DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1"
LR="-DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1"
HD="-DKUI_NATIVE_HEAP_RESTART_DIRECT=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED=1"
RX="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_DISC_CHECK_PASS=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT=1"
NAMED=425:8c00f3ec,1284:8c00f3e0,1285:8c00f3e0,206:8c00f330,207:8c00f330,1018:8c00f2e0,1019:8c00f2e8,169:8c00f3cc
for end in 8CED8588 $NE; do
  SDP=1 K_DEF="$R2 $F2 $LR $HD" R_BASE_EXTRA="$RX" R_EXTRA="$RX" NAMED=$NAMED \
    bash "$EV/cdda-f1-later-round-1b-step0/stage_f2b.sh" "$KT" "$T" "$T" "$M" $end "$O/check6-stage-$end" \
    > "$O/check6-stage-$end.txt" 2>&1
  sed -i "s#$B2_CORPUS#<corpus>#g; s#$KT#<K-UI fdec3387be2a tree>#g; s#$T#<reader tree>#g; s#$O/##g" "$O/check6-stage-$end.txt"
done
python3 -I - "$O/check6-stage-8CED8588.jsonl" "$O/check6-stage-$NE.jsonl" $NE <<'PY' | tee "$O/check6-compare.txt"
import json, sys
a = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[1])}
b = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[2])}
assert a.keys() == b.keys()
same = [i for i in a if a[i]['record'] == b[i]['record'] and a[i]['proto'] == b[i]['proto']]
print('records %d; the same record and the same stage answers at 8CED8588 and %s: %d; differ: %d'
      % (len(a), sys.argv[3], len(same), len(a) - len(same)))
for i in sorted(set(a) - set(same)):
    print(' ', i, '\n    8CED8588', json.dumps(a[i]['proto'], sort_keys=True), '\n    ' + sys.argv[3], json.dumps(b[i]['proto'], sort_keys=True))
for k in ('replay', 'release_head', 'coherence', 'placed'):
    print('at %s, %s true: %d' % (sys.argv[3], k, sum(bool(r['proto'].get(k)) for r in b.values())))
PY
python3 -I - "$EV/cdda-f1-later-round-2b/outputs/check6-stage-8CED8588.jsonl" "$O/check6-stage-8CED8588.jsonl" <<'PY' | tee -a "$O/check6-compare.txt"
import json, sys
a = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[1])}
b = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[2])}
print("against round 2b's check 6 at 8CED8588 (reader 9d30e9155a1e): ids equal %s; records equal %d; stage answers equal %d of %d"
      % (a.keys() == b.keys(), sum(a[i]['record'] == b[i]['record'] for i in a if i in b), sum(a[i]['proto'] == b[i]['proto'] for i in a if i in b), len(a)))
PY
