#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Step 0 of the F-1 later kinds round 2 build (docs/cdda-f1-later-round-2-spec.md 5): F-1's host review of a row
# (docs/cdda-f1-pool-table.md 5.2) on the start-up model's memory, for the three call-row programs: Rippin' Riders
# (US, 1017), Snow Surfers (PAL, 1173) and Spec Ops II: Omega Squad (PAL, 1216). Host only.
#   at the first initializer entry (the model's dump there):
#     stage_check     the stage's replay, entry phases, release head, placement (at the prototype's stage end),
#                     the stack rule (the model's SP there), the coherence check and the budget plan
#     call_at_entry   the call row's facts (spec 3.5, item 3) on the memory, and native_call_ok() itself
#   at the start-up call's return, and after each of the stage's three calls through the game's own allocator:
#     lease_at_return F-1's 11 lease checks (and the allocator code at each step)
#     stage_check     with STAGE_REPLAY_LIVE: the five live comparisons
#   Spec Ops II, at its second initializer entry in the model (with round 1's lease and EMU_LEASE2):
#     call_at_entry   the handler's step 2 facts: PR, R4, R5, the stack in the owner window
#   the first-submission controller-lock check (the round 1 console diagnosis, section 8), at the model's dump
#   just after the record's Maple initializer call returns:
#     lockcheck       the record replayed, then the delivered kui_vmu_native_live_prepare() (and with it
#                     kui_vmu_native_runtime_check()) as the worker's first submission runs it: the lock word must
#                     be the family's pointer, the manager cell the record's initial manager, and the answer not
#                     POINTER (-3); STATE (-4) is expected where the model makes no submission.
# The tools: round 1's step-0 stage_check.c and lease_at_return.c, the round 1 diagnosis's lockcheck.c, and this
# folder's call_at_entry.c, built from the prototype tree (this branch's head with the round 2 spec's proto.patch)
# with the CD music reader's stage defines (round 1's stage_defs_host.txt) and KUI_NATIVE_HEAP_RESTART_CALL.
# The records are the prototype K-UI's, by round 1's dump_records.sh harness compiled with the round 2 spec's K-UI
# switches, with the host-only bit-24 copy of the delivered reader 005d600b1889 (module_bit24.py).
# The model is round 1's (emu_r3s, generated source 8d184260...), and for Spec Ops II's second entry the round 2
# spec's emu_r2 (EMU_LEASE2), with round 1's hardware words.
# The owner's programs reach this folder only as scratch copies written by catfile.py (python3 -I), in <scratch>;
# the copies and the memory dumps are deleted at the end.
# usage, from the repository root:  B2_CORPUS=<bundle> bash <this folder>/run.sh <scratch>
set -e
R=$(pwd)
HERE=$(cd "$(dirname "$0")" && pwd)
EV=$R/docs/evidence
S0=$EV/cdda-f1-later-round-1-step0
SP1=$EV/cdda-f1-later-round-1-spec
SP2=$EV/cdda-f1-later-round-2-spec
DG=$EV/cdda-f1-later-round-1/console-2026-12-14/diagnosis
F=$EV/cdda-f1-study-2026-12-11
H=$EV/cdda-early-sdk-pd107-round-3-step0
P=$EV/cdda-early-sdk-pd107-penpen-memory-2026-12-13
C=$EV/cdda-early-sdk-cart-sound-buffer-2026-12-13
BD=$EV/cdda-groups-b-d-after-e1
M=$EV/cdda-f1-later-round-1/retail-native-cdda-005d600b1889.kui
STAGE_END=8ced68e8
O=$(readlink -f "${1:?scratch}"); G=${B2_CORPUS:?}/games
mkdir -p "$O/bin" "$O/d" "$O/g" "$O/rec"
# 1. The scratch copies of the three programs (python3 -I only).
PROGRAMS="1017:1017-MK-51010-RIPPIN-RIDERS 1173:1173-MK-5101050-SNOW-SURFERS 1216:1216-T45004D-50-SPEC-OPS2-OMEGA-SQUAD"
for p in $PROGRAMS; do k=${p%%:*}; dir=${p#*:}; mkdir -p "$O/g/$k"
  python3 -I "$SP2/catfile.py" "$G/$dir/IP.BIN" > "$O/g/$k/IP.BIN"
  python3 -I "$SP2/catfile.py" "$G/$dir/1ST_READ.BIN" > "$O/g/$k/1ST_READ.BIN"
  echo "program $k: 1ST_READ.BIN $(stat -c %s "$O/g/$k/1ST_READ.BIN") bytes, SHA-256 $(sha256sum < "$O/g/$k/1ST_READ.BIN" | cut -c1-64)"
done
# 2. The prototype tree: this branch's head with proto.patch.
if [ ! -d "$O/proto" ]; then mkdir -p "$O/proto"; git -C "$R" archive HEAD | tar -x -C "$O/proto"
  (cd "$O/proto" && git apply "$SP2/proto.patch"); fi
echo "tree: $(git -C "$R" rev-parse --short=12 HEAD) with proto.patch $(sha256sum < "$SP2/proto.patch" | cut -c1-64)"
# 3. The records: round 1's dump_records.sh harness, compiled with the round 2 spec's K-UI switches, run with the
#    bit-24 copy of 005d600b1889 on the scratch copies.
python3 -I "$SP2/module_bit24.py" "$M" 01000000 "$O/fd.kui" > /dev/null
echo "module: bit-24 copy $(sha256sum < "$O/fd.kui" | cut -c1-64)"
python3 -I "$SP1/make_route426zt.py" "$EV/cdda-early-sdk-pd107-round-3/route426.c" "$O/bin/zt.c"
python3 -I - "$O/bin/zt.c" "$O/bin/route426_dump.c" <<'PY'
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
python3 -I - "$O/proto/tests/test_games_native_cache.c" "$O/bin/test_games_native_cache.c" <<'PY'
import sys
s = open(sys.argv[1]).read()
head = ("    bool *proof,uint32_t *layout_rule,bool heap_v201) {\n    io.allocator_seen=heap_v201;\n")
assert s.count(head) == 1
s = s.replace(head, head + "    if(!io.authored_resolution) {++io.builds;return kui_vmu_native_resolution_cache_build_heap(image,bytes,"
              "address,wire,wire_bytes,out,marks,rules,proof,layout_rule,heap_v201);}\n")
open(sys.argv[2], 'w').write(s)
PY
KSRC="src/core/vmu_native_program.c src/core/vmu_native_cache_seed.c src/core/vmu_native_resolution_cache.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c"
KDEF="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_ZERO_TAIL_ALLOWED=1 -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1"
(cd "$O/proto" && cc -std=c11 -O1 -g -w -fno-pie -no-pie -Wl,--wrap=kui_sha256_update $KDEF -I include -I "$O/bin" -I tests \
  "$O/bin/route426_dump.c" $KSRC src/core/hash.c src/core/data.c -o "$O/bin/route426_dump")
: > "$O/rec/paths.tsv"
for p in $PROGRAMS; do k=${p%%:*}; printf '%s\t%s\n' "$k" "$O/g/$k/1ST_READ.BIN" >> "$O/rec/paths.tsv"; done
cut -f2 "$O/rec/paths.tsv" | DUMP_WIRE="$O/rec/rec" xargs -d '\n' "$O/bin/route426_dump" "$O/fd.kui" > "$O/rec/rows.jsonl"
n=0
while IFS="$(printf '\t')" read -r k path; do
  n=$((n+1))
  echo "K-UI $k: $(sed -n ${n}p "$O/rec/rows.jsonl" | python3 -I -c 'import json,sys;r=json.load(sys.stdin);print(r["result"],"|",r.get("log",r.get("lines","")))')"
  head -c 1024 "$O/rec/rec.$n" > "$O/rec/$k.wire"; tail -c 32 "$O/rec/rec.$n" > "$O/rec/$k.digest"; cp "$O/rec/rec.$n" "$O/rec/$k.rec"
  echo "record $k: $(sha256sum < "$O/rec/$k.wire" | cut -c1-64)"
done < "$O/rec/paths.tsv"
# 4. The tools, from the prototype tree with the reader's stage defines, the zero tail and the call rows.
SD="$(cat "$S0/stage_defs_host.txt") -DKUI_NATIVE_HEAP_RESTART_CALL=1"
python3 -I "$F/proto/make_coherence_host.py" "$O/proto" "$O/bin/coherence_host.inc"
REST="src/core/vmu_native_program.c src/core/vmu_native_discovery.c src/core/vmu_native_runtime.c
 src/core/vmu_native_stage_placement.c src/core/hash.c src/core/data.c src/core/native_sdk_sci_family.c
 src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/vmu_native_layout.c"
CORE=src/core
( cd "$O/proto"
  cc -std=c11 -O2 -w $SD -I "$O/bin" -I include -I src/core "$S0/stage_check.c" \
    src/core/vmu_native_resolution_cache.c src/core/vmu_native_heap.c src/core/vmu_native_heap_budget.c $REST \
    "$BD/stub.c" -o "$O/bin/stage_check"
  cc -std=c11 -O2 -w $SD -I include -I src/core "$S0/lease_at_return.c" \
    src/core/vmu_native_resolution_cache.c src/core/vmu_native_heap.c $REST "$BD/stub.c" -o "$O/bin/lease_at_return"
  cc -std=c11 -O2 -w $SD -I include -I src/core "$DG/lockcheck.c" $CORE/vmu_native_resolution_cache.c \
    $CORE/vmu_native_heap.c $CORE/vmu_native_program.c $CORE/vmu_native_discovery.c $CORE/vmu_native_runtime.c \
    $CORE/vmu_native_live.c $CORE/vmu_native_stage_placement.c $CORE/hash.c $CORE/data.c \
    $CORE/native_sdk_sci_family.c $CORE/vmu_native_exit.c $CORE/vmu_native_patch.c $CORE/vmu_native_layout.c \
    "$BD/stub.c" -o "$O/bin/lockcheck"
  cc -std=c11 -O1 -w -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_HEAP_RESTART=1 \
    -DKUI_VMU_NATIVE_READONLY_PROBE=1 -DKUI_VMU_NATIVE_PERSISTENT_PROBE=1 -DKUI_NATIVE_HEAP_RESTART_ROUTINE=1 \
    -DKUI_NATIVE_HEAP_RESTART_START=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_HEAP_RESTART_CALL=1 \
    -I include -I src/loader -I tests "$HERE/call_at_entry.c" src/core/vmu_native_patch.c src/core/hash.c src/core/data.c \
    -o "$O/bin/call_at_entry" )
python3 -I "$H/make_emu_r3s.py" "$EV/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py" "$P/make_emu_pd107.py" \
  "$C/make_emu_sound.py" "$F/emu.c" "$O/bin/emu_r3s.c"
python3 -I "$SP2/make_emu_r2.py" "$O/bin/emu_r3s.c" "$O/bin/emu_r2.c"
cc -O2 -w "$O/bin/emu_r3s.c" -o "$O/bin/emu_r3s"; cc -O2 -w "$O/bin/emu_r2.c" -o "$O/bin/emu_r2"
echo "model $(sha256sum < "$O/bin/emu_r3s.c" | cut -c1-64) (generated source); with EMU_LEASE2 $(sha256sum < "$O/bin/emu_r2.c" | cut -c1-64)"
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000
js() { python3 -I -c "import sys,json;d=json.load(sys.stdin);print($1)"; }
# 5. Each program (the calls' run takes no after-steps limit: with one, the model stops one step after the return,
#    before the calls).: models_r2.txt's initializer, allocate, release, start-up return, pool bytes, second return.
model() {  # model K INIT ALLOC REL RET R5 RET2
  k=$1 init=$2 a=$3 rl=$4 ret=$5 r5=$6 ret2=$7
  ENV="EMU_HW=$HW"; B="$O/g/$k/IP.BIN"; X="$O/g/$k/1ST_READ.BIN"
  echo "== $k: at the first initializer entry ($init)"
  env $ENV EMU_DUMP="$O/d/$k.entry" "$O/bin/emu_r3s" "$B" "$X" 60000000 $init 1 > "$O/$k.entry.json" 2> "$O/$k.entry.err" || true
  js "'  model: step %d R4 %s R5 %s PR %s SP %s'%(d['hits'][0]['steps'],d['hits'][0]['r4'],d['hits'][0]['r5'],d['hits'][0]['pr'],d['hits'][0]['sp'])" < "$O/$k.entry.json"
  sp=$(js "d['hits'][0]['sp']" < "$O/$k.entry.json")
  sc=$("$O/bin/stage_check" "$X" "$O/rec/$k.wire" "$O/rec/$k.digest" $STAGE_END $sp)
  echo "  the record, the stage's checks and the budget plan (stage_check): $sc"
  echo "  the call row's facts on the memory (call_at_entry): $("$O/bin/call_at_entry" "$X" "$O/d/$k.entry")"
  echo "== $k: at the start-up call's return ($ret) and after the stage's three calls"
  env $ENV EMU_DUMP="$O/d/$k.ret" "$O/bin/emu_r3s" "$B" "$X" 60000000 $ret 1 > "$O/$k.ret.json" 2> "$O/$k.ret.err" || true
  l=$("$O/bin/lease_at_return" "$X" "$O/rec/$k.wire" "$O/rec/$k.digest" $STAGE_END "$O/d/$k.ret" $sp)
  alloc=$(echo "$l" | js "d['allocate']"); rel=$(echo "$l" | js "d['release']")
  ph=$(echo "$l" | js "d['placeholder_bytes']"); lb=$(echo "$l" | js "d['lease_bytes']")
  env $ENV EMU_DUMP="$O/d/$k.ret" EMU_CALL="$alloc,$ph;$alloc,$lb;$rel,@1" "$O/bin/emu_r3s" "$B" "$X" 60000000 $ret \
    > "$O/$k.calls.json" 2> "$O/$k.calls.err" || true
  python3 -I -c "import sys,json;h=json.load(sys.stdin)['hits'][-1];print('  model: step %d SP %s; stage-window writes to the end of the calls %s; low reader area writes %s'%(h['steps'],h['sp'],'-'.join(h['stage_writes']),'-'.join(h['reader_low_writes'])))" < "$O/$k.calls.json"
  grep '^{"call"' "$O/$k.calls.err" | sed 's/^/  call: /'
  c1=$(grep '^{"call":1' "$O/$k.calls.err" | js "d['r0']"); c2=$(grep '^{"call":2' "$O/$k.calls.err" | js "d['r0']")
  echo "  the lease (lease_at_return): $("$O/bin/lease_at_return" "$X" "$O/rec/$k.wire" "$O/rec/$k.digest" $STAGE_END "$O/d/$k.ret" $sp "$O/d/$k.ret.1" $c1 "$O/d/$k.ret.2" $c2 "$O/d/$k.ret.3")"
  echo "  live comparisons at the return: $(STAGE_REPLAY_LIVE="$O/d/$k.ret" "$O/bin/stage_check" "$X" "$O/rec/$k.wire" "$O/rec/$k.digest" $STAGE_END $sp | js "json.dumps(d.get('live')),d.get('live_code_bytes'),d.get('exit_count')")"
  echo "  live comparisons after the three calls: $(STAGE_REPLAY_LIVE="$O/d/$k.ret.3" "$O/bin/stage_check" "$X" "$O/rec/$k.wire" "$O/rec/$k.digest" $STAGE_END $sp | js "json.dumps(d.get('live'))")"
  if [ "$k" = 1216 ]; then
    echo "== $k: the second initializer entry (round 1's lease at the start-up return, EMU_LEASE2 at $ret2)"
    env $ENV EMU_LEASE="$ret,$a,$rl,$(printf %x $((0x$r5-0x47000-0x40))),47000" EMU_LEASE2=$ret2 \
      "$O/bin/emu_r2" "$B" "$X" 60000000 $init > "$O/$k.second.json" 2> "$O/$k.second.err" || true
    python3 -I -c "import sys,json;d=json.load(sys.stdin);print('  model: entries %s'%'; '.join('step %d R4 %s R5 %s PR %s SP %s'%(h['steps'],h['r4'],h['r5'],h['pr'],h['sp']) for h in d['hits']))" < "$O/$k.second.json"
    grep -E '^\{"lease(2)?_calls"' "$O/$k.second.err" | sed 's/^/  /' || true
    h2=$(js "' '.join(d['hits'][1][x] for x in ('pr','r4','r5','sp'))" < "$O/$k.second.json")
    echo "  step 2's facts at the second entry (call_at_entry): $("$O/bin/call_at_entry" "$X" "$O/d/$k.entry" $h2 | js "json.dumps(d['later_entry'])")"
  fi
  echo "== $k: the first-submission controller-lock check"
  rl0=$("$O/bin/lockcheck" "$X" "$O/rec/$k.rec")
  lc=$(echo "$rl0" | js "d['layout_call']"); back=$(printf %08x $((0x$lc + 4)))
  pool=$(echo "$sc" | js "d['pool']"); payload=$(printf %08x $((0x$pool + 0x20)))
  lockw=$(echo "$rl0" | js "d['lock_cell']"); mgr=$(echo "$rl0" | js "d['manager_cell']")
  env $ENV EMU_DUMP="$O/d/$k.maple" EMU_WATCH="$(printf %08x $((0x$lockw & 0x1fffffff))),$(printf %08x $((0x$mgr & 0x1fffffff)))" \
    "$O/bin/emu_r3s" "$B" "$X" 1500000000 $back 1 > "$O/$k.maple.json" 2> "$O/$k.maple.err" || true
  python3 -I -c "import sys,json;d=json.load(sys.stdin);h=d['hits'];print('  model: the Maple call %s returns to %s: %s'%(sys.argv[1],sys.argv[2],('step %d SP %s'%(h[0]['steps'],h[0]['sp'])) if h else 'NOT REACHED (%s at %s, step %d)'%(d['end'],d['pc'],d['steps'])))" $lc $back < "$O/$k.maple.json"
  grep '^{"watch"' "$O/$k.maple.err" | sed 's/^/  /' || true
  if [ -s "$O/d/$k.maple" ]; then
    echo "  lockcheck (payload $payload): $("$O/bin/lockcheck" "$X" "$O/rec/$k.rec" "$O/d/$k.maple" $payload)"
  else
    echo "  lockcheck: no dump (the model did not reach the Maple call's return); the record's facts: $rl0"
  fi
  DD=$O/d; for f in $(ls "$DD"); do rm -f "${DD:?}/${f:?}"; done
}
grep -v '^#' "$SP2/models_r2.txt" | while read -r name dir init a rl ret r5 ret2 skip; do
  model $name $init $a $rl $ret $r5 $ret2
done
# The scratch copies hold the programs: delete them.
for p in $PROGRAMS; do k=${p%%:*}; for f in IP.BIN 1ST_READ.BIN; do rm -f "${O:?}/g/${k:?}/${f:?}"; done; done
echo "done"
