#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 2b, section 0's amendment, item 4: K-UI's launch check over the 426 on the new base, in the
# study's form (round 1b's route_run.sh with SDP=1, round 1's compare426.py; read in place). Five runs:
#   A  base tree (A1's K-UI source with remote Main merged), A1's reader 75805fbde542 (word FF8003FF)
#   E  base tree, A1's reader with bit 22 (FFC003FF, module_bits_a1.py)
#   B  prototype tree (make_proto_kui.py on the base tree), FFC003FF, _ALLOWED=1
#   C  prototype tree, A1's reader (FF8003FF), _ALLOWED=1
#   D  prototype tree, FFC003FF, _ALLOWED=0 (the withdraw value)
# A is compared with A1's accepted check 4 rows (K-UI 24e67e824a4c, the same reader) as well.
# usage: B2_CORPUS=... check4.sh BASE_TREE PROTO_TREE A1.kui FFC.kui OUTDIR
set -e
H=$(cd "$(dirname "$0")" && pwd); EV=$(git -C "$H" rev-parse --show-toplevel)/docs/evidence; SP=$EV/cdda-f1-later-round-1b-spec
BT=$(readlink -f "$1"); PT=$(readlink -f "$2"); FF8=$(readlink -f "$3"); FFC=$(readlink -f "$4"); O=$(readlink -f "$5")
BASE="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1 -DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1"
run() { SDP=1 EXTRA_DEF="$4" bash "$SP/route_run.sh" "$2" "$3" "$O/route426-$1.jsonl" 2>&1 | sed "s#$B2_CORPUS#<corpus>#g; s#$BT#base#g; s#$PT#proto#g" | sed "s/^/$1 /"; }
{ run A "$BT" "$FF8" "$BASE"
  run E "$BT" "$FFC" "$BASE"
  run B "$PT" "$FFC" "$BASE -DKUI_NATIVE_HEAP_RESTART_DIRECT=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED=1"
  run C "$PT" "$FF8" "$BASE -DKUI_NATIVE_HEAP_RESTART_DIRECT=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED=1"
  run D "$PT" "$FFC" "$BASE -DKUI_NATIVE_HEAP_RESTART_DIRECT=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED=0"; } > "$O/route426-runs.log"
C=$EV/cdda-f1-later-round-1-spec/compare426.py
for p in "a1 A $EV/cdda-disc-check-a1/outputs/check4-route-E-a1.jsonl" "base-ffc E" "proto-ffc B" "proto-ff8 C" "proto-withdrawn D"; do
  set -- $p; base=${3:-$O/route426-A.jsonl}
  { echo "\$ compare426.py $(basename $base) route426-$2.jsonl"; python3 -I $C "$base" "$O/route426-$2.jsonl"; } > "$O/compare-$1.txt"
done
cmp -s "$EV/cdda-disc-check-a1/outputs/check4-route-E-a1.jsonl" "$O/route426-A.jsonl" && echo "A = A1's check 4 rows, byte for byte" || echo "A differs from A1's check 4 rows in bytes"
python3 -I - "$EV/cdda-f1-later-round-2b-spec/outputs/route426-proto-ffc.jsonl" "$O/route426-B.jsonl" <<'PY'
import json, sys
a = {r['id']: r for r in map(json.loads, open(sys.argv[1]))}; b = {r['id']: r for r in map(json.loads, open(sys.argv[2]))}
for i in ('1018-T22901D-50-ROADSTERS', '1019-T22901N-ROADSTERS-RC7', '169-6107174-COOL-BOARDERS-BURRRN'):
    print('%s record study %s, here %s: %s' % (i, a[i]['record'], b[i]['record'], 'equal' if a[i]['record'] == b[i]['record'] else 'DIFFERENT'))
PY
