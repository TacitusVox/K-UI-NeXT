#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 2b, section 0's amendment, item 5: step 0 again (spec section 5) on the new base, in the
# study's form (its README section 3, commands 6, 11 and 12). Programs read in place, through catfile.py pipes.
#   1. K-UI's proofs: the study's heapcheck.c and exitcheck.c built from BASE_TREE as their headers say (K-UI's
#      defines for vmu_native_heap.o, taken from the base K-UI's build), on the four;
#   2. the stage: round 2's stage_r2.sh, K-UI's records from PROTO_TREE with FFC.kui, today's stage source in
#      BASE_TREE, at each STAGE_END given, with the stacks the study's model gives at the first heap call;
#   3. the standing lock check: route_run.sh with DUMP on PROTO_TREE and FFC.kui for the four, then
#      lock_r2b_amend.sh; the census guard against the Vigilante 8 diagnosis's normalizers.jsonl.
# usage: B2_CORPUS=... LOCK_TMP=<scratch> step0.sh BASE_TREE PROTO_TREE FFC.kui OUTDIR HEAP_DEFINES STAGE_END...
set -e
H=$(cd "$(dirname "$0")" && pwd); EV=$(git -C "$H" rev-parse --show-toplevel)/docs/evidence
SE=$EV/cdda-f1-later-round-2b-spec; D2=$EV/cdda-f1-later-round-2-spec; SP=$EV/cdda-f1-later-round-1b-spec
BT=$(readlink -f "$1"); PT=$(readlink -f "$2"); FFC=$(readlink -f "$3"); O=$(readlink -f "$4"); HD=$5; shift 5
G=$B2_CORPUS/games; W=$(mktemp -d -p "$LOCK_TMP"); trap 'rm -rf "${W:?}"' EXIT; mkdir -p "$O/lock"
P="1018-T22901D-50-ROADSTERS 1019-T22901N-ROADSTERS-RC7 169-6107174-COOL-BOARDERS-BURRRN 170-T36901M-COOL-BOARDERS-BURRRN"
# 1. K-UI's proofs
( cd "$BT" && cc -std=c11 -O1 -w -iquote src/core -I include $HD "$SE/heapcheck.c" src/core/hash.c src/core/vmu_native_program.c \
    -Wl,--unresolved-symbols=ignore-in-object-files -o "$W/heapcheck" &&
  cc -std=c11 -O1 -w -I include -DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_PD107=1 \
    "$SE/exitcheck.c" src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/hash.c \
    -Wl,--unresolved-symbols=ignore-in-object-files -o "$W/exitcheck" )
{ for p in $P; do k=${p%%-*}; case $k in 1018) skip=8c01568a;; 1019) skip=8c01550a;; *) skip=;; esac
    echo "== $k${skip:+ (excused load $skip)}"; python3 -I "$D2/catfile.py" "$G/$p/1ST_READ.BIN" | "$W/heapcheck" $skip; done
  for p in $P; do echo "== ${p%%-*}"; python3 -I "$D2/catfile.py" "$G/$p/1ST_READ.BIN" | "$W/exitcheck"; done; } > "$O/heapcheck-exitcheck.txt"
cmp -s <(cat "$SE/outputs/heapcheck.txt" "$SE/outputs/exitcheck.txt") "$O/heapcheck-exitcheck.txt" \
  && echo "1. K-UI's proofs: equal to the study's heapcheck.txt and exitcheck.txt" || echo "1. K-UI's proofs: DIFFER from the study's"
# 2. the stage
BASE="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1 -DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1"
DIR="$BASE -DKUI_NATIVE_HEAP_RESTART_DIRECT=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED=1"
for end in "$@"; do
  EXTRA_DEF="$DIR" bash "$D2/stage_r2.sh" "$PT" "$BT" "$FFC" "$end" 1018:8C00F2E0 1019:8C00F2E8 169:8C00F3CC \
    > "$O/stage-$end.txt" 2> "$O/stage-$end.err"
  sed -i "s#$B2_CORPUS#<corpus>#g; s#$BT#base#g; s#$PT#proto#g" "$O/stage-$end.err"
  echo "2. stage at $end: $(grep -c '"replay":true,.*"release_head":true,"coherence":true,"placed":true,.*"stack_today":true' "$O/stage-$end.txt") of 3 replay, release head, coherence, placement and stack rule"
done
# 3. the lock check
SDP=1 EXTRA_DEF="$DIR" DUMP="$W/rec" bash "$SP/route_run.sh" "$PT" "$FFC" "$W/four.jsonl" 1018 1019 169 170 2> "$W/route.err"
python3 -I -c "
import json,sys
for l in open(sys.argv[1]):
    r=json.loads(l)
    if r['result']=='READY': print(json.dumps(r,sort_keys=True))" "$W/four.jsonl" > "$O/lock/records.jsonl"
LOCK_TMP=$LOCK_TMP bash "$H/lock_r2b_amend.sh" "$PT" "$W/rec" "$O/lock"; echo "exit $?" > "$O/lock/lock-run.log"
python3 -I - "$EV/cdda-f1-later-round-1/console-2026-12-14/diagnosis/outputs/normalizers.jsonl" <<'PY' > "$O/lock/census.txt"
import json, sys
want = ('1018-', '1019-', '169-', '170-')
for l in open(sys.argv[1]):
    r = json.loads(l); i = r.get('id', '')
    if i.startswith(want): print('%s lock_cell %s normalizer_stores %s' % (i, r.get('lock_cell'), r.get('normalizer_stores')))
PY
echo "3. lock check: $(grep -c ' PASS$' "$O/lock/lock-summary.txt") PASS; census: $(cat "$O/lock/census.txt" | tr '\n' ';')"
for f in "$O"/lock/*.json "$O"/lock/*.txt; do cmp -s "$f" "$SE/outputs/lock/$(basename "$f")" && s=same || s=DIFFERS; echo "   $(basename "$f") vs the study's: $s"; done
