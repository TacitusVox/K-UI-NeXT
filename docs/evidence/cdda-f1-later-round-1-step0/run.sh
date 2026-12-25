#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Step 0 of the F-1 later kinds round 1 build (docs/cdda-f1-later-round-1-spec.md 5): the rest of F-1's host review
# of a row (docs/cdda-f1-pool-table.md 5.2) on the start-up model's memory, for the four zero-tail programs:
# Vigilante 8: Second Offense (PAL 1399, US 1400) and Star Wars Demolition (PAL 1232, US 1233). Host only.
#   2 the budget plan: stage_check (with the replay, entry phases, release head, placement, stack rule with the
#                      reserve and coherence it runs before it, over the prefix the selection takes)
#   3 the start order: route_at_call (the stage's SCI route admission over the prefix) on the model's memory at the
#                      initializer's entry; the interrupt table's writes before the call (EMU_WATCH)
#   4 the lease:       lease_at_return (F-1's 11 checks, and the allocator code at each step) through the game's
#                      own allocator, on the model's memory at the call's return and after each of the stage's
#                      three calls; the model's writes into the stage window and the low reader area
#   5 the live code:   stage_check with STAGE_REPLAY_LIVE, at the return and after the three calls
# The tools are round 4's step-0 stage_check.c and lease_at_return.c and the F-1 study's route_at_call.c, each
# taught the prototype's selection (and the first two the reserve), built from the spec's prototype tree (80513522
# with proto.patch) with the CD music reader's stage defines and KUI_NATIVE_ZERO_TAIL (stage_defs_host.txt).
# The records are the prototype's, written by the spec's dump_records.sh with the host-only bit-26 copy of
# 36dda6dc085a (module_bit26.py); their SHA-256 must be the spec's (f01b1d33, c815e026, 77d6f4a2, 0d92cbb9).
# The model is the spec's run_models.sh model (emu_r3s, the same hardware words, no waits or skips), stopped at
# the initializer's entry and at the start-up call's return (models.txt's addresses).
# usage, from the repository root:  B2_CORPUS=<bundle> bash docs/evidence/cdda-f1-later-round-1-step0/run.sh <scratch>
# <scratch> is outside the repository: it holds trees, records and memory dumps (the dumps hold the programs);
# the dumps are removed at the end.
set -e
R=$(pwd)
E=docs/evidence/cdda-f1-later-round-1-step0
SP=docs/evidence/cdda-f1-later-round-1-spec
F=docs/evidence/cdda-f1-study-2026-12-11
H=docs/evidence/cdda-early-sdk-pd107-round-3-step0
R3=docs/evidence/cdda-early-sdk-pd107-round-3
P=docs/evidence/cdda-early-sdk-pd107-penpen-memory-2026-12-13
C=docs/evidence/cdda-early-sdk-cart-sound-buffer-2026-12-13
BD=docs/evidence/cdda-groups-b-d-after-e1
M=$R/$R3/retail-native-cdda-36dda6dc085a.kui
STAGE_END=8ced6388
O=$(readlink -f ${1:?scratch}); G=${B2_CORPUS:?}/games
mkdir -p $O/bin $O/d
# 1. The trees: the spec's scratch base (80513522) and its prototype (proto.patch).
if [ ! -d $O/base ]; then mkdir -p $O/base; git archive 80513522 | tar -x -C $O/base; fi
if [ ! -d $O/proto ]; then cp -a $O/base $O/proto; (cd $O/proto && git apply $R/$SP/proto.patch); fi
# 2. The records: the prototype K-UI's launch check with the bit-26 copy of the reader.
python3 -I $SP/module_bit26.py $M $O/bit26.kui
bash $SP/dump_records.sh $O/proto $O/bit26.kui $O/rec 1399 1400 1232 1233 2>/dev/null
n=0
while IFS="$(printf '\t')" read -r id path; do
  n=$((n+1)); k=${id%%-*}
  head -c 1024 $O/rec/rec.$n > $O/rec/$k.wire; tail -c 32 $O/rec/rec.$n > $O/rec/$k.digest
  echo "record $k: $(sha256sum < $O/rec/$k.wire | cut -c1-64)"
done < $O/rec/paths.tsv
# 3. The tools, from the prototype tree with the reader's stage defines and KUI_NATIVE_ZERO_TAIL.
SD="$(cat $R/$E/stage_defs_host.txt)"
python3 -I $F/proto/make_coherence_host.py $O/proto $O/bin/coherence_host.inc
REST="src/core/vmu_native_program.c src/core/vmu_native_discovery.c src/core/vmu_native_runtime.c
 src/core/vmu_native_stage_placement.c src/core/hash.c src/core/data.c src/core/native_sdk_sci_family.c
 src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/vmu_native_layout.c"
cd $O/proto
cc -std=c11 -O2 -w $SD -I $O/bin -I include -I src/core $R/$E/stage_check.c \
  src/core/vmu_native_resolution_cache.c src/core/vmu_native_heap.c src/core/vmu_native_heap_budget.c $REST \
  $R/$BD/stub.c -o $O/bin/stage_check
cc -std=c11 -O2 -w $SD -I include -I src/core $R/$E/lease_at_return.c \
  src/core/vmu_native_resolution_cache.c src/core/vmu_native_heap.c $REST $R/$BD/stub.c -o $O/bin/lease_at_return
cc -std=c11 -O2 -w $SD -I include -I src/core $R/$E/route_at_call.c src/core/native_sdk_sci_route.c \
  src/core/vmu_native_heap.c $REST $R/$BD/stub.c -o $O/bin/route_at_call
cd $R
python3 -I $H/make_emu_r3s.py docs/evidence/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py $P/make_emu_pd107.py \
  $C/make_emu_sound.py $F/emu.c $O/bin/emu_r3s.c
cc -O2 -w $O/bin/emu_r3s.c -o $O/bin/emu_r3s
echo "model $(sha256sum < $O/bin/emu_r3s.c | cut -c1-64) (generated source)"
echo "tools: $(ls $O/bin | grep -v '\.c$' | grep -v '\.inc$' | tr '\n' ' ')"
# 4. The model, as run_models.sh runs it, for each program.
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000
model() {  # model K FOLDER INIT RET
  k=$1 dir=$G/$2 init=$3 ret=$4
  ENV="EMU_HW=$HW"
  B="$dir/IP.BIN"; X="$dir/1ST_READ.BIN"
  # At the initializer's entry: the dump, VBR and SR; the route admission there.
  env $ENV EMU_DUMP=$O/d/$k.entry $O/bin/emu_r3s $B $X 60000000 $init 1 > $O/$k.entry.json 2> $O/$k.entry.err || true
  v=$(grep '^{"vbr"' $O/$k.entry.err | tail -1)
  vbr=$(echo "$v" | python3 -I -c "import sys,json;print(json.load(sys.stdin)['vbr'])")
  sr=$(echo "$v" | python3 -I -c "import sys,json;print(json.load(sys.stdin)['sr'])")
  echo "== $k: at the initializer's entry ($init)"
  python3 -I -c "import sys,json;h=json.load(sys.stdin)['hits'][0];print('  model: step %d R4 %s R5 %s PR %s SP %s marks %d%d%d%d; stage-window writes %s; low reader area writes %s'%(h['steps'],h['r4'],h['r5'],h['pr'],h['sp'],h['m4'],h['m5'],h['mpr'],h['msp'],'-'.join(h['stage_writes']),'-'.join(h['reader_low_writes'])))" < $O/$k.entry.json
  echo "  3 route admission (route_at_call): $($O/bin/route_at_call $O/d/$k.entry $X $vbr $sr $O/rec/$k.wire)"
  t=$(printf %08x $(( (0x$vbr + 0x600) & 0x1fffffff ))); s=$(printf %08x $(( (0x$vbr + 0x25c) & 0x1fffffff )))
  env $ENV EMU_WATCH=$t,$s $O/bin/emu_r3s $B $X 60000000 $init 1 > /dev/null 2> $O/$k.watch.err || true
  grep '^{"watch"' $O/$k.watch.err | tail -1 | python3 -I -c "import sys,json;w=json.load(sys.stdin)['watch'];print('  3 the interrupt table before the call: VBR %s, table copy (VBR+0x600) writes %d, ERI slot (VBR+0x25C) writes %d'%(sys.argv[1],w[0]['writes_before_first_break'],w[1]['writes_before_first_break']))" $vbr
  sp=$(python3 -I -c "import sys,json;print(json.load(sys.stdin)['hits'][0]['sp'])" < $O/$k.entry.json)
  echo "  2 the record and the budget plan (stage_check): $($O/bin/stage_check $X $O/rec/$k.wire $O/rec/$k.digest $STAGE_END $sp)"
  # At the call's return: the dump; the sizes; then the stage's three calls through the game's allocator.
  env $ENV EMU_DUMP=$O/d/$k.ret $O/bin/emu_r3s $B $X 60000000 $ret 1 > $O/$k.ret.json 2> $O/$k.ret.err || true
  a=$($O/bin/lease_at_return $X $O/rec/$k.wire $O/rec/$k.digest $STAGE_END $O/d/$k.ret $sp)
  alloc=$(echo "$a" | python3 -I -c "import sys,json;print(json.load(sys.stdin)['allocate'])")
  rel=$(echo "$a" | python3 -I -c "import sys,json;print(json.load(sys.stdin)['release'])")
  ph=$(echo "$a" | python3 -I -c "import sys,json;print(json.load(sys.stdin)['placeholder_bytes'])")
  lb=$(echo "$a" | python3 -I -c "import sys,json;print(json.load(sys.stdin)['lease_bytes'])")
  env $ENV EMU_DUMP=$O/d/$k.ret EMU_CALL="$alloc,$ph;$alloc,$lb;$rel,@1" $O/bin/emu_r3s $B $X 60000000 $ret \
    > $O/$k.calls.json 2> $O/$k.calls.err || true
  echo "== $k: at the call's return ($ret) and after the stage's three calls"
  python3 -I -c "import sys,json;h=json.load(sys.stdin)['hits'][-1];print('  model: step %d SP %s; stage-window writes to the end of the calls %s; low reader area writes %s'%(h['steps'],h['sp'],'-'.join(h['stage_writes']),'-'.join(h['reader_low_writes'])))" < $O/$k.calls.json
  grep '^{"call"' $O/$k.calls.err | sed 's/^/  call: /'
  c1=$(grep '^{"call":1' $O/$k.calls.err | python3 -I -c "import sys,json;print(json.load(sys.stdin)['r0'])")
  c2=$(grep '^{"call":2' $O/$k.calls.err | python3 -I -c "import sys,json;print(json.load(sys.stdin)['r0'])")
  echo "  4 the lease (lease_at_return): $($O/bin/lease_at_return $X $O/rec/$k.wire $O/rec/$k.digest $STAGE_END $O/d/$k.ret $sp $O/d/$k.ret.1 $c1 $O/d/$k.ret.2 $c2 $O/d/$k.ret.3)"
  echo "  5 live comparisons at the return: $(STAGE_REPLAY_LIVE=$O/d/$k.ret $O/bin/stage_check $X $O/rec/$k.wire $O/rec/$k.digest $STAGE_END $sp | python3 -I -c "import sys,json;d=json.load(sys.stdin);print(json.dumps(d.get('live')),d.get('live_code_bytes'),d.get('exit_count'))")"
  echo "  5 live comparisons after the three calls: $(STAGE_REPLAY_LIVE=$O/d/$k.ret.3 $O/bin/stage_check $X $O/rec/$k.wire $O/rec/$k.digest $STAGE_END $sp | python3 -I -c "import sys,json;d=json.load(sys.stdin);print(json.dumps(d.get('live')))")"
  DD=$O/d; for f in $(ls $DD); do rm -f "${DD:?}/${f:?}"; done
}
# models.txt's initializer and start-up call return (spec evidence).
model 1399 1399-T13002D-VIGILANTE-8-SECOND-OFFENSE 8c033adc 8c05bace
model 1400 1400-T13002N-VIGILANTE-8-SECOND-OFFENSE 8c033adc 8c05bace
model 1232 1232-T13010D-05-STAR-WARS-DEMOLITION 8c0c1030 8c0c0890
model 1233 1233-T23003N-STAR-WARS-DEMOLITION 8c0c13d0 8c0c0c30
