#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Check 3 (docs/cdda-cleopatra-study.md 4.5): Cleopatra Fortune's own program (156, private, read in place) through the
# reader's side of the launch, on the start-up model's memory. The review F-1's rows had
# (../cdda-f1-later-round-1-step0/run.sh), for this program, with this reader's own stage switches:
#   the stage's replay of K-UI's record, its entries, release head, placement, stack rule, lock gate shapes, budget;
#   the stage's SCI route admission at the initializer's entry;
#   the lease through the game's own allocator, at the call's return and after the stage's three calls;
#   the live windows the stage compares: allocator, release, exits, the pd 2.02 submit window, completion slot.
# usage, from the tree: B2_CORPUS=<bundle> launch_path.sh WIRE DIGEST STAGE_ELF STAGE_DEFS SCRATCH
#   WIRE, DIGEST: K-UI's record of 156 (record.sh). STAGE_DEFS: a file with the reader stage's -D switches.
# SCRATCH holds dumps with the program in them; they are removed at the end.
set -e
R=$(pwd); H=$(cd "$(dirname "$0")" && pwd); V=docs/evidence
W=$(readlink -f "$1"); D=$(readlink -f "$2"); ELF=$3; SD=$(cat "$4"); O=$(readlink -f "$5"); G=${B2_CORPUS:?}/games
F=$V/cdda-f1-study-2026-12-11; L=$V/cdda-f1-later-round-1-step0; C=$V/cdda-early-sdk-cart-sound-buffer-2026-12-13
P=$V/cdda-early-sdk-pd107-penpen-memory-2026-12-13; BD=$V/cdda-groups-b-d-after-e1/stub.c
STAGE_END=$(sh-elf-nm "$ELF" | awk '$3=="__retail_stage_bss_end"{print $1}')
mkdir -p "$O/bin" "$O/d"
python3 -I "$H/launch_path.py" . "$O/bin"
REST="src/core/vmu_native_program.c src/core/vmu_native_discovery.c src/core/vmu_native_runtime.c
 src/core/vmu_native_stage_placement.c src/core/hash.c src/core/data.c src/core/native_sdk_sci_family.c
 src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/vmu_native_layout.c"
RC="src/core/vmu_native_resolution_cache.c src/core/vmu_native_heap.c"
cc -std=c11 -O2 -w $SD -I "$O/bin" -I include -I src/core "$O/bin/stage_check.c" $RC src/core/vmu_native_heap_budget.c \
  $REST $BD -o "$O/bin/stage_check"
cc -std=c11 -O2 -w $SD -I include -I src/core $L/lease_at_return.c $RC $REST $BD -o "$O/bin/lease_at_return"
cc -std=c11 -O2 -w $SD -I include -I src/core $L/route_at_call.c src/core/native_sdk_sci_route.c src/core/vmu_native_heap.c \
  $REST $BD -o "$O/bin/route_at_call"
python3 -I $V/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py $V/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py \
  $P/make_emu_pd107.py $C/make_emu_sound.py $F/emu.c "$O/bin/emu_r3s.c"
cc -O2 -w "$O/bin/emu_r3s.c" -o "$O/bin/emu_r3s"
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000
INIT=8c01459c RET=8c03b4de B=$G/156-T16603M-CLEOPATRA-FORTUNE/IP.BIN X=$G/156-T16603M-CLEOPATRA-FORTUNE/1ST_READ.BIN
echo "record $(sha256sum < "$W" | cut -c1-64), stage end $STAGE_END"
json() { python3 -I -c "import sys,json;d=json.load(sys.stdin);$1"; }
env EMU_HW=$HW EMU_DUMP="$O/d/entry" "$O/bin/emu_r3s" "$B" "$X" 60000000 $INIT 1 > "$O/entry.json" 2> "$O/entry.err" || true
v=$(grep '^{"vbr"' "$O/entry.err" | tail -1)
echo "== at the initializer's entry ($INIT)"
json "h=d['hits'][0];print('  model: step %d R4 %s R5 %s PR %s SP %s; stage-window writes %s; low reader area writes %s'%(h['steps'],h['r4'],h['r5'],h['pr'],h['sp'],'-'.join(h['stage_writes']),'-'.join(h['reader_low_writes'])))" < "$O/entry.json"
sp=$(json "print(d['hits'][0]['sp'])" < "$O/entry.json")
echo "  stage_check: $("$O/bin/stage_check" "$X" "$W" "$D" "$STAGE_END" "$sp")"
echo "  route admission: $("$O/bin/route_at_call" "$O/d/entry" "$X" "$(echo "$v" | json "print(d['vbr'])")" "$(echo "$v" | json "print(d['sr'])")" "$W")"
env EMU_HW=$HW EMU_DUMP="$O/d/ret" "$O/bin/emu_r3s" "$B" "$X" 60000000 $RET 1 > "$O/ret.json" 2> "$O/ret.err" || true
a=$("$O/bin/lease_at_return" "$X" "$W" "$D" "$STAGE_END" "$O/d/ret" "$sp")
calls=$(echo "$a" | json "print('%s,%s;%s,%s;%s,@1'%(d['allocate'],d['placeholder_bytes'],d['allocate'],d['lease_bytes'],d['release']))")
env EMU_HW=$HW EMU_DUMP="$O/d/ret" EMU_CALL="$calls" "$O/bin/emu_r3s" "$B" "$X" 60000000 $RET > "$O/calls.json" 2> "$O/calls.err" || true
echo "== at the call's return ($RET) and after the stage's three calls"
grep '^{"call"' "$O/calls.err" | sed 's/^/  call: /'
c1=$(grep '^{"call":1' "$O/calls.err" | json "print(d['r0'])"); c2=$(grep '^{"call":2' "$O/calls.err" | json "print(d['r0'])")
echo "  the lease: $("$O/bin/lease_at_return" "$X" "$W" "$D" "$STAGE_END" "$O/d/ret" "$sp" "$O/d/ret.1" "$c1" "$O/d/ret.2" "$c2" "$O/d/ret.3")"
for w in ret ret.3; do
  echo "  the live windows, $w: $(STAGE_REPLAY_LIVE="$O/d/$w" "$O/bin/stage_check" "$X" "$W" "$D" "$STAGE_END" "$sp" | json "print(json.dumps(d.get('live')),d.get('live_code_bytes'),d.get('exit_count'))")"
done
rm -rf "${O:?}/d"
