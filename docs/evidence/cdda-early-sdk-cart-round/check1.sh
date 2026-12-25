#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Early SDK CART fix (docs/cdda-early-sdk-cart-spec.md 4.2), checks 1 and 2. Host only, original-backed.
# Check 1: the diagnosis's rerun.sh (docs/evidence/cdda-early-sdk-cart-2026-12-12/rerun.sh) steps 1 to 5, with the
#   prototype's two builds replaced by builds of the new source (this repository). "Production" is round 1's source,
#   a clean worktree BASE at the base commit. Every output must equal the stored one: in all.jsonl the "alt" answers
#   are the new source's (switch on and off) where the stored file has the prototype's.
# Check 2: static_all.py with nesting_roles built from the new source (the same counts), and early_family() from the
#   new source on CART's and Super Speed Racing's memory at the start-up call (live_family.c).
# usage: sh check1.sh BUNDLE OUT BASE    (run from the repository root; OUT an empty scratch folder outside it)
set -eu
BUNDLE=$1; OUT=$2; BASE=$3; G=$BUNDLE/games
E=docs/evidence/cdda-early-sdk-cart-2026-12-12; F=docs/evidence/cdda-f1-study-2026-12-11; H=docs/evidence/cdda-early-sdk-cart-round
DEF=$(cat docs/evidence/cdda-groups-b-d-after-e1/DEF.txt)
SRC="src/core/vmu_native_program.c src/core/hash.c src/core/data.c src/core/vmu_native_heap.c
 src/core/vmu_native_discovery.c src/core/vmu_native_runtime.c src/core/vmu_native_stage_placement.c
 src/core/native_sdk_sci_family.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/vmu_native_layout.c
 docs/evidence/cdda-groups-b-d-after-e1/stub.c"
BSRC=$(for s in $SRC; do case $s in docs/*) echo $s;; *) echo $BASE/$s;; esac; done)
ON="-DKUI_NATIVE_SDK_SCI_STRUCTURAL=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_SCI_EARLY_LOOP=1"
OFF="-DKUI_NATIVE_SDK_SCI_STRUCTURAL=1 -DKUI_NATIVE_EARLY_SDK=1"
BR="-DROUTE_C=\"$BASE/src/core/native_sdk_sci_route.c\""
mkdir -p "$OUT/bin" "$OUT/dumps" "$OUT/out"
same() { cmp -s "$OUT/out/$1" "$E/outputs/$1" && echo "$1: equal to the stored file" || echo "$1: DIFFERS"; }
# 1. The model and lease harness (unchanged); the route step by step: production (BASE) and the new source, on and off.
cc -O2 -w $F/emu.c -o "$OUT/bin/emu"
cc -std=c11 -O2 -w $(cat $F/proto/stage_defs_host.txt) -I include -I src/core $F/lease_at_return.c \
  src/core/vmu_native_heap.c src/core/hash.c src/core/data.c -o "$OUT/bin/lease_at_return"
cc -std=c11 -O2 -w $DEF $ON "$BR" -I $BASE/include -I $BASE/src/core $E/route_steps.c $BSRC -o "$OUT/bin/route_steps"
cc -std=c11 -O2 -w $DEF $OFF "$BR" -I $BASE/include -I $BASE/src/core $E/route_steps.c $BSRC -o "$OUT/bin/route_steps_off"
cc -std=c11 -O2 -w $DEF $ON -I include -I src/core $E/route_steps.c $SRC -o "$OUT/bin/route_steps_new"
cc -std=c11 -O2 -w $DEF $OFF -I include -I src/core $E/route_steps.c $SRC -o "$OUT/bin/route_steps_new_off"
cc -std=c11 -O2 -w $ON "$BR" -I $BASE/include -I $BASE/src/core $E/nesting_roles.c $BASE/src/core/hash.c $BASE/src/core/data.c \
  -o "$OUT/bin/nesting_roles"
cc -std=c11 -O2 -w $ON -I include -I src/core $E/nesting_roles.c src/core/hash.c src/core/data.c -o "$OUT/bin/nesting_roles_new"
cc -std=c11 -O2 -w $DEF $ON -I include -I src/core $H/live_family.c $SRC -o "$OUT/bin/live_family"
B="$OUT/bin"
prog() { python3 -I -c "import sys;print(open(sys.argv[1],'rb').read(0x70)[0x60:0x70].decode().strip())" "$G/$1/IP.BIN"; }
hit() { python3 -I -c "
import sys,json
for l in open(sys.argv[1]):
    r=json.loads(l)
    if r['id']==sys.argv[2]: h=r['hits'][0]; print(h['at'],h['steps'],h['r4'],h['r5'],h['pr'],h['sp'])" $F/model-base.jsonl "$1"; }
# 2. The moment (rerun.sh step 2, production).
{
for g in 455-MK-51007-CART-RACING 1280-HDR-0013-SUPER-SPEED-RACING 1444-T8111N-WETRIXPLUS; do
  set -- $(hit $g); P="$G/$g/$(prog $g)"
  V=$(EMU_DUMP="$OUT/dumps/m.bin" "$B/emu" "$G/$g/IP.BIN" "$P" $(($2+16)) $1 1 2>&1 >/dev/null | tail -1)
  VBR=$(echo "$V" | python3 -I -c "import sys,json;print(json.load(sys.stdin)['vbr'])")
  SR=$(echo "$V" | python3 -I -c "import sys,json;print(json.load(sys.stdin)['sr'])")
  echo "== $g at the start-up call $1 (step $2), pool $3+$4, return $5, VBR $VBR SR $SR"
  "$B/route_steps" "$OUT/dumps/m.bin" "$P" $VBR $SR
  if [ $g = 455-MK-51007-CART-RACING ]; then
    EMU_DUMP="$OUT/dumps/r.bin" "$B/emu" "$G/$g/IP.BIN" "$P" $(($2+100000000)) $5 1 > /dev/null 2>&1
    L=$("$B/lease_at_return" "$P" "$OUT/dumps/r.bin" $3 $4 $6)
    echo "lease harness, at the initializer's return: $L"
    A=$(echo "$L" | python3 -I -c "import sys,json;d=json.load(sys.stdin);print('%s,%s;%s,%s;%s,@1'%(d['allocate'],d['placeholder_bytes'],d['allocate'],d['lease_bytes'],d['release']))")
    EMU_DUMP="$OUT/dumps/r.bin" EMU_CALL="$A" "$B/emu" "$G/$g/IP.BIN" "$P" $(($2+100000000)) $5 2> "$OUT/calls.txt" > /dev/null || true
    echo "== $g at the initializer's return ($5), then the stage's three allocator calls ($A):"
    grep '^{"call"' "$OUT/calls.txt"
    V=$(grep '^{"vbr"' "$OUT/calls.txt" | tail -1)
    "$B/route_steps" "$OUT/dumps/r.bin.3" "$P" $(echo "$V" | python3 -I -c "import sys,json;d=json.load(sys.stdin);print(d['vbr'],d['sr'])")
    rm -f "$OUT/dumps/r.bin" "$OUT/dumps/r.bin.1" "$OUT/dumps/r.bin.2" "$OUT/dumps/r.bin.3"
  fi
  rm -f "$OUT/dumps/m.bin"
done
} > "$OUT/out/moment.txt"
same moment.txt
# 3. The 41 early-SDK programs (production); the table; the writers.
python3 -I $E/run_set.py "$G" "$B/emu" "$B/route_steps" "$B/nesting_roles" $F/model-base.jsonl \
  docs/evidence/cdda-early-sdk-2026-12-12/outputs/inputs.txt "$OUT/dumps" 4 > "$OUT/out/set.jsonl"
python3 -I $E/tally.py "$OUT/out/set.jsonl" > "$OUT/out/tally.txt"
python3 -I $E/writers.py "$G" "$B/emu" "$OUT/out/set.jsonl" > "$OUT/out/writers.txt"
for f in set.jsonl tally.txt writers.txt; do same $f; done
# 4. The nesting mode's parts (production); every one of the 426 files.
{
for g in 455-MK-51007-CART-RACING 1280-HDR-0013-SUPER-SPEED-RACING 1444-T8111N-WETRIXPLUS 752-17701N-MONACO-GRAND-PRIX; do
  echo "== $g, file"; "$B/nesting_roles" "$G/$g/$(prog $g)"; done
g=455-MK-51007-CART-RACING; set -- $(hit $g); P="$G/$g/$(prog $g)"
EMU_DUMP="$OUT/dumps/m.bin" "$B/emu" "$G/$g/IP.BIN" "$P" $(($2+16)) $1 1 > /dev/null 2>&1
echo "== $g, memory at the start-up call"; "$B/nesting_roles" "$P" "$OUT/dumps/m.bin"; rm -f "$OUT/dumps/m.bin"
} > "$OUT/out/nesting-roles.txt"
python3 -I $E/static_all.py "$G" "$B/nesting_roles" > "$OUT/out/static-all.txt"
for f in nesting-roles.txt static-all.txt; do same $f; done
# 5. The new source (in the prototype's place) against production at every start-up call the model reaches.
python3 -I $E/run_set.py "$G" "$B/emu" "$B/route_steps" "$B/nesting_roles" $F/model-base.jsonl all "$OUT/dumps" 4 \
  "$B/route_steps_new" "$B/route_steps_off" "$B/route_steps_new_off" > "$OUT/out/all.jsonl"
python3 -I $E/compare.py "$OUT/out/all.jsonl" > "$OUT/out/compare.txt"
for f in all.jsonl compare.txt; do same $f; done
# Check 2: the new source's nesting_roles on the 426 files; early_family() from the new source on the live images.
python3 -I $E/static_all.py "$G" "$B/nesting_roles_new" > "$OUT/out/check2-static-all-new.txt"
cmp -s "$OUT/out/check2-static-all-new.txt" "$E/outputs/static-all.txt" && echo "check2 static-all (new source): equal to the stored file" \
  || echo "check2 static-all (new source): DIFFERS"
{
for g in 455-MK-51007-CART-RACING 1280-HDR-0013-SUPER-SPEED-RACING; do
  set -- $(hit $g); P="$G/$g/$(prog $g)"
  EMU_DUMP="$OUT/dumps/m.bin" "$B/emu" "$G/$g/IP.BIN" "$P" $(($2+16)) $1 1 > /dev/null 2>&1
  echo "== $g at the start-up call $1, early_family() from the new source (switch on)"
  "$B/live_family" "$OUT/dumps/m.bin" "$P"; rm -f "$OUT/dumps/m.bin"
done
} > "$OUT/out/check2-live.txt"
cat "$OUT/out/check2-live.txt"
cd "$OUT/out" && sha256sum moment.txt set.jsonl tally.txt writers.txt nesting-roles.txt static-all.txt all.jsonl compare.txt \
  check2-static-all-new.txt check2-live.txt
