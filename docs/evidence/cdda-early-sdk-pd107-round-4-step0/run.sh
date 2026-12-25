#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Step 0 of the pd 1.07 round 4 build (docs/cdda-early-sdk-pd107-round-4-spec.md 5): F-1's host review of a row
# (docs/cdda-f1-pool-table.md 5.2), checks 2 to 5, on the start-up model's memory, for Godzilla Generations (502)
# and Monaco Grand Prix Racing Simulation 2 (J, 753). Host only.
#   2 the record:      stage_check (replay, entry phases, release head, placement, stack rule, coherence, budget
#                      plan); K-UI's admission of the record for the packaged reader (F-1's admits.c)
#   3 the start order: F-1's route_at_call.c (the stage's SCI route admission) on the model's memory at the
#                      initializer's entry; the interrupt table's writes before the call (EMU_WATCH)
#   4 the lease:       lease_at_return (F-1's 11 checks, and the allocator code at each step) through the game's
#                      own allocator, on the model's memory at the call's return and after each of the stage's
#                      three calls; the model's writes into the stage window and the low reader area
#   5 the live code:   stage_check with STAGE_REPLAY_LIVE, at the return and after the three calls
# Then F-1's controls of the tools, on 502 (not the wrapper-shift one: the coherence check returns at once for
# family 5, so moving the wrapper cannot show anything).
# The tools are built from 98e7183e with the CD music reader 36dda6dc085a's stage defines (stage_defs_host.txt);
# admits.c with K-UI 98e7183e1f40's games_retail.o switches (kui_games_retail_defs.txt, from its build log). The records are the
# prototype's (the spec's make_r4_proto.py on 98e7183e), written by round 3's route426.c as the spec's
# stage_replay.sh writes them; their SHA-256 must be 1b872102... (502) and 943ba477... (753).
# The model is the spec's step0-run.sh's (round 3's step-0 model, emu_r3s, with its waits, skips and file stand-ins).
# usage, from the repository root:  B2_CORPUS=<bundle> bash docs/evidence/cdda-early-sdk-pd107-round-4-step0/run.sh <scratch>
# <scratch> is outside the repository: it holds trees, records and memory dumps (the dumps hold the programs).
set -e
R=$(pwd)
E=docs/evidence/cdda-early-sdk-pd107-round-4-step0
S4=docs/evidence/cdda-early-sdk-pd107-round-4-spec
F=docs/evidence/cdda-f1-study-2026-12-11
H=docs/evidence/cdda-early-sdk-pd107-round-3-step0
R3=docs/evidence/cdda-early-sdk-pd107-round-3
P=docs/evidence/cdda-early-sdk-pd107-penpen-memory-2026-12-13
C=docs/evidence/cdda-early-sdk-cart-sound-buffer-2026-12-13
BD=docs/evidence/cdda-groups-b-d-after-e1
M=$R/$R3/retail-native-cdda-36dda6dc085a.kui
STAGE_END=8ced6388
O=$(readlink -f ${1:?scratch}); G=${B2_CORPUS:?}/games
mkdir -p $O/bin $O/rec $O/d
# 1. The trees: the accepted source and the prototype.
if [ ! -d $O/base ]; then mkdir -p $O/base; git archive 98e7183e | tar -x -C $O/base; fi
if [ ! -d $O/proto ]; then cp -a $O/base $O/proto; python3 -I $S4/make_r4_proto.py $O/proto; fi
# 2. The records, from the prototype's launch check (round 3's route426.c, writing each READY record).
python3 -I - "$R/$R3/route426.c" "$O/bin/route426_dump.c" <<'PY'
import sys
s = open(sys.argv[1]).read()
old = '            printf(",\\"stored\\":%s",pending?"true":"false");'
assert s.count(old) == 1
s = s.replace(old, '''            if(seeded && getenv("DUMP_WIRE")) {
                char name[600];snprintf(name,sizeof(name),"%s.%d",getenv("DUMP_WIRE"),dump_n);
                FILE *o=fopen(name,"wb");fwrite(wire,1,1024u,o);fwrite(pin,1,32u,o);fclose(o);
            }
''' + old)
old = '        allocator_clear();rule_module(boot,(size_t)length,true,published);'
assert s.count(old) == 1
s = s.replace(old, '        dump_n++;\n' + old)
s = s.replace('#include "test_games_native_cache.c"', '#include "test_games_native_cache.c"\nstatic int dump_n;', 1)
open(sys.argv[2], 'w').write(s)
PY
python3 -I - $O/proto/tests/test_games_native_cache.c "$O/bin/test_games_native_cache.c" <<'PY'
import sys
s = open(sys.argv[1]).read()
head = ("    bool *proof,uint32_t *layout_rule,bool heap_v201) {\n    io.allocator_seen=heap_v201;\n")
assert s.count(head) == 1
s = s.replace(head, head + "    if(!io.authored_resolution) {++io.builds;return kui_vmu_native_resolution_cache_build_heap(image,bytes,"
              "address,wire,wire_bytes,out,marks,rules,proof,layout_rule,heap_v201);}\n")
open(sys.argv[2], 'w').write(s)
PY
SRC="src/core/vmu_native_program.c src/core/vmu_native_cache_seed.c src/core/vmu_native_resolution_cache.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c"
KDEF="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1"
(cd $O/proto && cc -std=c11 -O1 -g -w -fno-pie -no-pie -Wl,--wrap=kui_sha256_update $KDEF -I include -I $O/bin -I tests \
  $O/bin/route426_dump.c $SRC src/core/hash.c src/core/data.c -o $O/bin/route426_dump)
python3 -I -c "
import sys;sys.path.insert(0,sys.argv[1]);import corpus
c=corpus.load();want=sys.argv[2:]
print('\n'.join(c[i]['id']+'\t'+c[i]['path'] for i in sorted(c) if any(c[i]['id'].split('-')[0]==w for w in want)))" \
  "$R/docs/evidence/cdda-b2-study-2026-12-05" 502 753 > $O/paths.tsv
cut -f2 $O/paths.tsv | DUMP_WIRE="$O/rec/r" xargs -d '\n' $O/bin/route426_dump "$M" > $O/rec/rows.jsonl
n=0
while IFS="$(printf '\t')" read -r id path; do
  n=$((n+1)); k=${id%%-*}
  head -c 1024 $O/rec/r.$n > $O/rec/$k.wire; tail -c 32 $O/rec/r.$n > $O/rec/$k.digest
  echo "record $k: $(sha256sum < $O/rec/$k.wire | cut -c1-64)"
done < $O/paths.tsv
# 3. The tools, from 98e7183e with the reader's stage defines.
SD="$(cat $R/$E/stage_defs_host.txt)"
python3 -I $F/proto/make_coherence_host.py $O/base $O/bin/coherence_host.inc
REST="src/core/vmu_native_program.c src/core/vmu_native_discovery.c src/core/vmu_native_runtime.c
 src/core/vmu_native_stage_placement.c src/core/hash.c src/core/data.c src/core/native_sdk_sci_family.c
 src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/vmu_native_layout.c"
cd $O/base
cc -std=c11 -O2 -w $SD -I $O/bin -I include -I src/core $R/$E/stage_check.c \
  src/core/vmu_native_resolution_cache.c src/core/vmu_native_heap.c src/core/vmu_native_heap_budget.c $REST \
  $R/$BD/stub.c -o $O/bin/stage_check
cc -std=c11 -O2 -w $SD -I include -I src/core $R/$E/lease_at_return.c \
  src/core/vmu_native_resolution_cache.c src/core/vmu_native_heap.c $REST $R/$BD/stub.c -o $O/bin/lease_at_return
cc -std=c11 -O2 -w $SD -I include -I src/core $R/$F/route_at_call.c src/core/native_sdk_sci_route.c \
  src/core/vmu_native_heap.c $REST $R/$BD/stub.c -o $O/bin/route_at_call
cc -std=c11 -O2 -w $(cat $R/$E/kui_games_retail_defs.txt) -I include -I src/core $R/$F/proto/admits.c \
  src/core/vmu_native_resolution_cache.c src/core/vmu_native_heap.c src/core/vmu_native_discovery_pd109.c \
  src/core/vmu_native_discovery_pd107.c $REST $R/$BD/stub.c -o $O/bin/admits
cd $R
python3 -I $H/make_emu_r3s.py docs/evidence/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py $P/make_emu_pd107.py \
  $C/make_emu_sound.py $F/emu.c $O/bin/emu_r3s.c
cc -O2 -w $O/bin/emu_r3s.c -o $O/bin/emu_r3s
echo "tools: $(ls $O/bin | grep -v '\.c$' | grep -v '\.inc$' | tr '\n' ' ')"
# 4. The model, as step0-run.sh runs it (waits, skips, file stand-ins), for each program.
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000
model() {  # model K FOLDER INIT RET JUMPS SKIPS OPEN READ FLAG
  k=$1 dir=$G/$2 init=$3 ret=$4 jumps=$5 skips=$6 open=$7 read=$8 flag=$9
  python3 -I $P/sizes.py "$dir/startup-info.json" > $O/$k.sizes
  ENV="EMU_HW=$HW EMU_JUMP=$jumps EMU_SKIP=$skips EMU_FS=$open,$read,$O/$k.sizes EMU_FSFLAG=$flag"
  B="$dir/IP.BIN"; X="$dir/1ST_READ.BIN"
  # At the initializer's entry: the dump, VBR and SR; the route admission there.
  env $ENV EMU_DUMP=$O/d/$k.entry $O/bin/emu_r3s $B $X 60000000 $init 1 > $O/$k.entry.json 2> $O/$k.entry.err || true
  v=$(grep '^{"vbr"' $O/$k.entry.err | tail -1)
  vbr=$(echo "$v" | python3 -I -c "import sys,json;print(json.load(sys.stdin)['vbr'])")
  sr=$(echo "$v" | python3 -I -c "import sys,json;print(json.load(sys.stdin)['sr'])")
  echo "== $k: at the initializer's entry ($init)"
  python3 -I -c "import sys,json;h=json.load(sys.stdin)['hits'][0];print('  model: step %d R4 %s R5 %s PR %s SP %s marks %d%d%d%d; stage-window writes %s; low reader area writes %s'%(h['steps'],h['r4'],h['r5'],h['pr'],h['sp'],h['m4'],h['m5'],h['mpr'],h['msp'],'-'.join(h['stage_writes']),'-'.join(h['reader_low_writes'])))" < $O/$k.entry.json
  echo "  3 route admission (route_at_call): $($O/bin/route_at_call $O/d/$k.entry $X $vbr $sr)"
  t=$(printf %08x $(( (0x$vbr + 0x600) & 0x1fffffff ))); s=$(printf %08x $(( (0x$vbr + 0x25c) & 0x1fffffff )))
  env $ENV EMU_WATCH=$t,$s $O/bin/emu_r3s $B $X 60000000 $init 1 > /dev/null 2> $O/$k.watch.err || true
  grep '^{"watch"' $O/$k.watch.err | tail -1 | python3 -I -c "import sys,json;w=json.load(sys.stdin)['watch'];print('  3 the interrupt table before the call: VBR %s, table copy (VBR+0x600) writes %d, ERI slot (VBR+0x25C) writes %d'%(sys.argv[1],w[0]['writes_before_first_break'],w[1]['writes_before_first_break']))" $vbr
  sp=$(python3 -I -c "import sys,json;print(json.load(sys.stdin)['hits'][0]['sp'])" < $O/$k.entry.json)
  echo "  2 the record (stage_check): $($O/bin/stage_check $X $O/rec/$k.wire $O/rec/$k.digest $STAGE_END $sp)"
  echo "  2 K-UI's admission for the packaged reader: $(cd $O/rec && $O/bin/admits $M $k.wire)"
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
  python3 -I -c "import sys,json;h=json.load(sys.stdin)['hits'][-1];print('  model: step %d; stage-window writes to the end of the calls %s; low reader area writes %s'%(h['steps'],'-'.join(h['stage_writes']),'-'.join(h['reader_low_writes'])))" < $O/$k.calls.json
  grep '^{"call"' $O/$k.calls.err | sed 's/^/  call: /'
  c1=$(grep '^{"call":1' $O/$k.calls.err | python3 -I -c "import sys,json;print(json.load(sys.stdin)['r0'])")
  c2=$(grep '^{"call":2' $O/$k.calls.err | python3 -I -c "import sys,json;print(json.load(sys.stdin)['r0'])")
  echo "  4 the lease (lease_at_return): $($O/bin/lease_at_return $X $O/rec/$k.wire $O/rec/$k.digest $STAGE_END $O/d/$k.ret $sp $O/d/$k.ret.1 $c1 $O/d/$k.ret.2 $c2 $O/d/$k.ret.3)"
  echo "  5 live comparisons at the return: $(STAGE_REPLAY_LIVE=$O/d/$k.ret $O/bin/stage_check $X $O/rec/$k.wire $O/rec/$k.digest $STAGE_END $sp | python3 -I -c "import sys,json;d=json.load(sys.stdin);print(json.dumps(d.get('live')),d.get('live_code_bytes'),d.get('exit_count'))")"
  echo "  5 live comparisons after the three calls: $(STAGE_REPLAY_LIVE=$O/d/$k.ret.3 $O/bin/stage_check $X $O/rec/$k.wire $O/rec/$k.digest $STAGE_END $sp | python3 -I -c "import sys,json;d=json.load(sys.stdin);print(json.dumps(d.get('live')))")"
  if [ "$k" = 502 ]; then
    echo "== controls of the tools, on 502"
    echo "  the pool 32 bytes short -> $(POOL_SHORT=32 $O/bin/lease_at_return $X $O/rec/$k.wire $O/rec/$k.digest $STAGE_END $O/d/$k.ret $sp | python3 -I -c "import sys,json;print('bottom_fresh',json.load(sys.stdin)['bottom_fresh'])")"
    python3 -I - $O/d/$k.ret $init <<'PY'
import sys
d = bytearray(open(sys.argv[1], 'rb').read()); a = (int(sys.argv[2], 16) & 0x1fffffff) - 0x0c000000 + 4
d[a] ^= 1; open(sys.argv[1] + '.c', 'wb').write(d)
PY
    echo "  one changed byte in the allocator's live code -> $(STAGE_REPLAY_LIVE=$O/d/$k.ret.c $O/bin/stage_check $X $O/rec/$k.wire $O/rec/$k.digest $STAGE_END $sp | python3 -I -c "import sys,json;print('heap_code',json.load(sys.stdin)['live']['heap_code'])"); lease tool at the return -> $($O/bin/lease_at_return $X $O/rec/$k.wire $O/rec/$k.digest $STAGE_END $O/d/$k.ret.c $sp | python3 -I -c "import sys,json;print('code_unchanged_at_return',json.load(sys.stdin)['code_unchanged_at_return'])")"
    rm -f $O/d/$k.ret.c
    python3 -I -c "import sys;w=bytearray(open(sys.argv[1],'rb').read());w[len(w)//2]^=1;open(sys.argv[2],'wb').write(w)" $O/rec/$k.wire $O/rec/t.wire
    echo "  the record with one bit changed -> $($O/bin/stage_check $X $O/rec/t.wire $O/rec/$k.digest $STAGE_END $sp)"
    echo "  the record replayed on 753's program -> $($O/bin/stage_check $G/753-T17701M-MONACO-GRAND-PRIX-RACING-SIMULATION-2/1ST_READ.BIN $O/rec/$k.wire $O/rec/$k.digest $STAGE_END $sp)"
    echo "  a stack outside both windows (8C7FF000) -> $($O/bin/stage_check $X $O/rec/$k.wire $O/rec/$k.digest $STAGE_END 8c7ff000 | python3 -I -c "import sys,json;print('owner_stack',json.load(sys.stdin)['owner_stack'])")"
    echo "  the stage end moved up to the pool's begin (8C3BE080+0x200) -> $($O/bin/stage_check $X $O/rec/$k.wire $O/rec/$k.digest 8c3be280 $sp | python3 -I -c "import sys,json;print('placed',json.load(sys.stdin)['placed'])")"
  fi
}
# 502 Godzilla Generations: step0-run.sh's waits, skips and file stand-ins.
model 502 502-HDR-0004-GODZILLA-GENERATIONS 8c0d1b74 8c010222 \
  8c0e6078=8c0e607a,8c0f53a6=8c0f53c2,8c0f5448=8c0f5458,8c0f4478=8c0f4480 8c0d127c=0,8c0d0cbc=0,8c0d10e8=1 \
  8c0d137c 8c0d0dc4 48
# 753 Monaco Grand Prix Racing Simulation 2 (J).
model 753 753-T17701M-MONACO-GRAND-PRIX-RACING-SIMULATION-2 8c15e868 8c0f4820 \
  8c160a80=8c160a82,8c1626e6=8c162702,8c162788=8c162798,8c1617b8=8c1617c0 8c15df58=0,8c15d86c=0,8c15dcf0=1 \
  8c15e058 8c15d9cc 4c
rm -f $O/d/*
