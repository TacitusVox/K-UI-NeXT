#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 3, check 6 (docs/cdda-f1-later-round-3-spec.md 5 and section 0): the stage over the records.
# K-UI's records of the 426, written by the new K-UI's sources (TREE, with rounds 2's, 1b's and this round's K-UI
# switches) for the actual new reader's word, through round 1's stage_check.c built in TREE with the reader's stage
# switches (round 1b step 0's stage_f2b.sh, both stages from TREE with this round's switches), at round 1b's stage end
# 8CED6F08 and at the new reader's 8CED8148; the five late programs also with the start-up model's stack pointer at
# the heap call. Every record must give the same answers at both ends; the five must pass. SDP=1: the harness's reader
# module carries the SDK proof record, as the delivered readers do, so that the extended records (MDK2's) are written.
# usage: B2_CORPUS=... check6.sh TREE NEW_READER.kui OUTDIR
set -e
H=$(cd "$(dirname "$0")" && pwd); EV=$(git -C "$H" rev-parse --show-toplevel)/docs/evidence
T=$(readlink -f "$1"); M=$(readlink -f "$2"); O=$(readlink -f "$3")
R2="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1"
F2="-DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1"
LR="-DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1"
RX="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_LATE_ROUTE=1"
NAMED=425:8c00f3ec,1284:8c00f3e0,1285:8c00f3e0,206:8c00f330,207:8c00f330
for end in 8CED6F08 8CED8148; do
  SDP=1 K_DEF="$R2 $F2 $LR" R_BASE_EXTRA="$RX" R_EXTRA="$RX" NAMED=$NAMED \
    bash "$EV/cdda-f1-later-round-1b-step0/stage_f2b.sh" "$T" "$T" "$T" "$M" $end "$O/check6-stage-$end" \
    > "$O/check6-stage-$end.txt" 2>&1
done
python3 -I - "$O/check6-stage-8CED6F08.jsonl" "$O/check6-stage-8CED8148.jsonl" <<'PY'
import json, sys
a = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[1])}
b = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[2])}
assert a.keys() == b.keys()
same = [i for i in a if a[i]['record'] == b[i]['record'] and a[i]['proto'] == b[i]['proto']]
print('records %d; the same record and the same stage answers at 8CED6F08 and 8CED8148: %d; differ: %d'
      % (len(a), len(same), len(a) - len(same)))
for i in sorted(set(a) - set(same)):
    print(' ', i, '\n    8CED6F08', json.dumps(a[i]['proto'], sort_keys=True), '\n    8CED8148', json.dumps(b[i]['proto'], sort_keys=True))
for k in ('replay', 'release_head', 'coherence', 'placed'):
    print('at 8CED8148, %s true: %d' % (k, sum(bool(r['proto'].get(k)) for r in b.values())))
PY
