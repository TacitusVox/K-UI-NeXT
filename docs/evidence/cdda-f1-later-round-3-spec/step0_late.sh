#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1's later kinds, round 3 spec: the rest of F-1's host review of a row (docs/cdda-f1-pool-table.md 5.2) on the
# start-up model's memory, for the late-route programs, as round 1's build ran it for its rows at its step 0
# (docs/evidence/cdda-f1-later-round-1-step0/run.sh on the main branch, commit 95c86abb). Host only.
#   2 the budget plan: stage_check (with the replay, entry phases, release head, placement, stack rule and
#                      coherence it runs before it, over the prefix the selection takes)
#   3 the start order: route_at_call (the stage's SCI route admission) on the model's memory at the initializer's
#                      entry; the interrupt table's writes before the call (EMU_WATCH). For a late program the
#                      admission is expected to fail and the writes to be 0: that is the late order.
#   4 the lease:       lease_at_return (F-1's 11 checks, and the allocator code at each step) through the game's
#                      own allocator, on the model's memory at the call's return and after each of the stage's
#                      three calls; the model's writes into the stage window and the low reader area
#   5 the live code:   stage_check with STAGE_REPLAY_LIVE, at the return and after the three calls
# The tools are round 1's step-0 stage_check.c, lease_at_return.c and route_at_call.c, unchanged, built in the
# round 3 prototype tree (PROTO: e3690f64 with proto.patch) with round 1's step-0 stage defines
# (stage_defs_host.txt). The records are the prototype K-UI's (round 1's dump_records.sh with EXTRA_DEF) for
# MODULE's word. The model is round 1's run_models.sh model (EMU: emu_r3s, the same hardware words, no waits or
# skips), stopped at the initializer's entry and at the start-up call's return (round 1's models.txt).
# usage: B2_CORPUS=... EXTRA_DEF=... step0_late.sh SCRATCH STEP0_DIR PROTO MODULE.kui EMU STAGE_END NAME...
# SCRATCH is outside the repository: it holds records and memory dumps (the dumps hold the programs); the dumps
# are removed after each program.
set -e
E=$(cd "$(dirname "$0")" && pwd); R=$(cd "$E/../../.." && pwd)
SP=$R/docs/evidence/cdda-f1-later-round-1-spec
F=$R/docs/evidence/cdda-f1-study-2026-12-11
BD=$R/docs/evidence/cdda-groups-b-d-after-e1
O=$(readlink -f "${1:?scratch}"); S0=$(readlink -f "$2"); PT=$(readlink -f "$3"); M=$(readlink -f "$4")
EMU=$(readlink -f "$5"); STAGE_END=$6; shift 6
G=${B2_CORPUS:?}/games
mkdir -p "$O/bin" "$O/d" "$O/rec"
# 1. The records: the prototype K-UI's launch check (round 1's dump_records.sh with EXTRA_DEF in its switches).
python3 -I - "$SP/dump_records.sh" "$O/dump_records.sh" "$SP" <<'PY'
import sys
s = open(sys.argv[1]).read()
old = 'E=$(cd "$(dirname "$0")" && pwd)\n'
assert s.count(old) == 1
s = s.replace(old, 'E=%s\n' % sys.argv[3])
old = '-DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_ZERO_TAIL_ALLOWED=1"\n'
assert s.count(old) == 1
s = s.replace(old, '-DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_ZERO_TAIL_ALLOWED=1 ${EXTRA_DEF:-}"\n')
open(sys.argv[2], 'w').write(s)
PY
bash "$O/dump_records.sh" "$PT" "$M" "$O/rec" "$@" 2>/dev/null
n=0
while IFS="$(printf '\t')" read -r id path; do
  n=$((n+1)); k=${id%%-*}
  head -c 1024 "$O/rec/rec.$n" > "$O/rec/$k.wire"; tail -c 32 "$O/rec/rec.$n" > "$O/rec/$k.digest"
  echo "record $k: $(sha256sum < "$O/rec/$k.wire" | cut -c1-64)"
done < "$O/rec/paths.tsv"
# 2. The tools, from the prototype tree with round 1's step-0 stage defines.
SD="$(cat "$S0/stage_defs_host.txt")"
python3 -I "$F/proto/make_coherence_host.py" "$PT" "$O/bin/coherence_host.inc"
REST="src/core/vmu_native_program.c src/core/vmu_native_discovery.c src/core/vmu_native_runtime.c
 src/core/vmu_native_stage_placement.c src/core/hash.c src/core/data.c src/core/native_sdk_sci_family.c
 src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/vmu_native_layout.c"
cd "$PT"
cc -std=c11 -O2 -w $SD -I "$O/bin" -I include -I src/core "$S0/stage_check.c" \
  src/core/vmu_native_resolution_cache.c src/core/vmu_native_heap.c src/core/vmu_native_heap_budget.c $REST \
  "$BD/stub.c" -o "$O/bin/stage_check"
cc -std=c11 -O2 -w $SD -I include -I src/core "$S0/lease_at_return.c" \
  src/core/vmu_native_resolution_cache.c src/core/vmu_native_heap.c $REST "$BD/stub.c" -o "$O/bin/lease_at_return"
cc -std=c11 -O2 -w $SD -I include -I src/core "$S0/route_at_call.c" src/core/native_sdk_sci_route.c \
  src/core/vmu_native_heap.c $REST "$BD/stub.c" -o "$O/bin/route_at_call"
cd "$R"
echo "tools: $(ls "$O/bin" | grep -v '\.c$' | grep -v '\.inc$' | tr '\n' ' ')"
# 3. The model, as round 1's run_models.sh runs it, for each program.
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000
model() {  # model K FOLDER INIT RET
  k=$1 dir=$G/$2 init=$3 ret=$4
  ENV="EMU_HW=$HW"
  B="$dir/IP.BIN"; X="$dir/$(python3 -I -c "import sys;print(open(sys.argv[1],'rb').read(0x70)[0x60:0x70].decode().strip())" "$dir/IP.BIN")"
  # At the initializer's entry: the dump, VBR and SR; the route admission there.
  env $ENV EMU_DUMP=$O/d/$k.entry $EMU $B $X 60000000 $init 1 > $O/$k.entry.json 2> $O/$k.entry.err || true
  v=$(grep '^{"vbr"' $O/$k.entry.err | tail -1)
  vbr=$(echo "$v" | python3 -I -c "import sys,json;print(json.load(sys.stdin)['vbr'])")
  sr=$(echo "$v" | python3 -I -c "import sys,json;print(json.load(sys.stdin)['sr'])")
  echo "== $k: at the initializer's entry ($init)"
  python3 -I -c "import sys,json;h=json.load(sys.stdin)['hits'][0];print('  model: step %d R4 %s R5 %s PR %s SP %s marks %d%d%d%d; stage-window writes %s; low reader area writes %s'%(h['steps'],h['r4'],h['r5'],h['pr'],h['sp'],h['m4'],h['m5'],h['mpr'],h['msp'],'-'.join(h['stage_writes']),'-'.join(h['reader_low_writes'])))" < $O/$k.entry.json
  echo "  3 route admission (route_at_call): $($O/bin/route_at_call $O/d/$k.entry $X $vbr $sr $O/rec/$k.wire || true)"
  t=$(printf %08x $(( (0x$vbr + 0x600) & 0x1fffffff ))); s=$(printf %08x $(( (0x$vbr + 0x25c) & 0x1fffffff )))
  env $ENV EMU_WATCH=$t,$s $EMU $B $X 60000000 $init 1 > /dev/null 2> $O/$k.watch.err || true
  grep '^{"watch"' $O/$k.watch.err | tail -1 | python3 -I -c "import sys,json;w=json.load(sys.stdin)['watch'];print('  3 the interrupt table before the call: VBR %s, table copy (VBR+0x600) writes %d, ERI slot (VBR+0x25C) writes %d'%(sys.argv[1],w[0]['writes_before_first_break'],w[1]['writes_before_first_break']))" $vbr
  sp=$(python3 -I -c "import sys,json;print(json.load(sys.stdin)['hits'][0]['sp'])" < $O/$k.entry.json)
  echo "  2 the record and the budget plan (stage_check): $($O/bin/stage_check $X $O/rec/$k.wire $O/rec/$k.digest $STAGE_END $sp || true)"
  # At the call's return: the dump; the sizes; then the stage's three calls through the game's allocator.
  env $ENV EMU_DUMP=$O/d/$k.ret $EMU $B $X 60000000 $ret 1 > $O/$k.ret.json 2> $O/$k.ret.err || true
  a=$($O/bin/lease_at_return $X $O/rec/$k.wire $O/rec/$k.digest $STAGE_END $O/d/$k.ret $sp || true)
  alloc=$(echo "$a" | python3 -I -c "import sys,json;print(json.load(sys.stdin)['allocate'])")
  rel=$(echo "$a" | python3 -I -c "import sys,json;print(json.load(sys.stdin)['release'])")
  ph=$(echo "$a" | python3 -I -c "import sys,json;print(json.load(sys.stdin)['placeholder_bytes'])")
  lb=$(echo "$a" | python3 -I -c "import sys,json;print(json.load(sys.stdin)['lease_bytes'])")
  env $ENV EMU_DUMP=$O/d/$k.ret EMU_CALL="$alloc,$ph;$alloc,$lb;$rel,@1" $EMU $B $X 60000000 $ret \
    > $O/$k.calls.json 2> $O/$k.calls.err || true
  echo "== $k: at the call's return ($ret) and after the stage's three calls"
  python3 -I -c "import sys,json;h=json.load(sys.stdin)['hits'][-1];print('  model: step %d SP %s; stage-window writes to the end of the calls %s; low reader area writes %s'%(h['steps'],h['sp'],'-'.join(h['stage_writes']),'-'.join(h['reader_low_writes'])))" < $O/$k.calls.json
  grep '^{"call"' $O/$k.calls.err | sed 's/^/  call: /'
  c1=$(grep '^{"call":1' $O/$k.calls.err | python3 -I -c "import sys,json;print(json.load(sys.stdin)['r0'])")
  c2=$(grep '^{"call":2' $O/$k.calls.err | python3 -I -c "import sys,json;print(json.load(sys.stdin)['r0'])")
  echo "  4 the lease (lease_at_return): $($O/bin/lease_at_return $X $O/rec/$k.wire $O/rec/$k.digest $STAGE_END $O/d/$k.ret $sp $O/d/$k.ret.1 $c1 $O/d/$k.ret.2 $c2 $O/d/$k.ret.3 || true)"
  echo "  5 live comparisons at the return: $(STAGE_REPLAY_LIVE=$O/d/$k.ret $O/bin/stage_check $X $O/rec/$k.wire $O/rec/$k.digest $STAGE_END $sp | python3 -I -c "import sys,json;d=json.load(sys.stdin);print(json.dumps(d.get('live')),d.get('live_code_bytes'),d.get('exit_count'))")"
  echo "  5 live comparisons after the three calls: $(STAGE_REPLAY_LIVE=$O/d/$k.ret.3 $O/bin/stage_check $X $O/rec/$k.wire $O/rec/$k.digest $STAGE_END $sp | python3 -I -c "import sys,json;d=json.load(sys.stdin);print(json.dumps(d.get('live')))")"
  DD=$O/d; for f in $(ls $DD); do rm -f "${DD:?}/${f:?}"; done
}
for name in "$@"; do
  l=$(grep "^$name " "$SP/models.txt")
  set -- $l
  model "$1" "$2" "$3" "$6"
done
