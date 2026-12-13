#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# CART diagnosis (docs/cdda-early-sdk-cart-spec.md): rebuild the host programs and rerun every output. Host only.
# usage: sh docs/evidence/cdda-early-sdk-cart-2026-12-12/rerun.sh BUNDLE OUT
#   BUNDLE: the unpacked CD-audio bundle of 20 November (the folder with library.json and games/).
#   OUT: an empty scratch folder outside the repository. The model's RAM dumps go there (they hold programs) and
#   are deleted after use. Run from the repository root. Prints whether each output equals the stored one.
set -eu
BUNDLE=$1; OUT=$2; G=$BUNDLE/games
E=docs/evidence/cdda-early-sdk-cart-2026-12-12; F=docs/evidence/cdda-f1-study-2026-12-11
DEF=$(cat docs/evidence/cdda-groups-b-d-after-e1/DEF.txt)
SRC="src/core/vmu_native_program.c src/core/hash.c src/core/data.c src/core/vmu_native_heap.c
 src/core/vmu_native_discovery.c src/core/vmu_native_runtime.c src/core/vmu_native_stage_placement.c
 src/core/native_sdk_sci_family.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/vmu_native_layout.c
 docs/evidence/cdda-groups-b-d-after-e1/stub.c"
ON="-DKUI_NATIVE_SDK_SCI_STRUCTURAL=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_SCI_EARLY_LOOP=1"
OFF="-DKUI_NATIVE_SDK_SCI_STRUCTURAL=1 -DKUI_NATIVE_EARLY_SDK=1"
mkdir -p "$OUT/bin" "$OUT/dumps" "$OUT/out"
same() { cmp -s "$OUT/out/$1" "$E/outputs/$1" && echo "$1: equal to the stored file" || echo "$1: DIFFERS"; }
# 1. The F-1 study's start-up model and lease harness, unchanged; the route step by step, production and prototype,
#    with the CD music reader stage's switch (on) and without it (off).
cc -O2 -w $F/emu.c -o "$OUT/bin/emu"
cc -std=c11 -O2 -w $(cat $F/proto/stage_defs_host.txt) -I include -I src/core $F/lease_at_return.c \
  src/core/vmu_native_heap.c src/core/hash.c src/core/data.c -o "$OUT/bin/lease_at_return"
python3 -I $E/proto.py "$(pwd)" "$OUT/proto" > /dev/null
cc -std=c11 -O2 -w $DEF $ON -I include -I src/core $E/route_steps.c $SRC -o "$OUT/bin/route_steps"
cc -std=c11 -O2 -w $DEF $OFF -I include -I src/core $E/route_steps.c $SRC -o "$OUT/bin/route_steps_off"
cc -std=c11 -O2 -w $DEF $ON "-DROUTE_C=\"$OUT/proto/native_sdk_sci_route.c\"" -I include -I src/core $E/route_steps.c $SRC \
  -o "$OUT/bin/route_steps_proto"
cc -std=c11 -O2 -w $DEF $OFF "-DROUTE_C=\"$OUT/proto/native_sdk_sci_route.c\"" -I include -I src/core $E/route_steps.c $SRC \
  -o "$OUT/bin/route_steps_proto_off"
cc -std=c11 -O2 -w $ON -I include -I src/core $E/nesting_roles.c src/core/hash.c src/core/data.c -o "$OUT/bin/nesting_roles"
B="$OUT/bin"
# 2. The moment: CART, Super Speed Racing and Wetrix+ (U) at the start-up call; CART again after the stage's three
#    calls into the game's allocator (placeholder, lease, release; sizes from the lease harness).
prog() { python3 -I -c "import sys;print(open(sys.argv[1],'rb').read(0x70)[0x60:0x70].decode().strip())" "$G/$1/IP.BIN"; }
hit() { python3 -I -c "
import sys,json
for l in open(sys.argv[1]):
    r=json.loads(l)
    if r['id']==sys.argv[2]: h=r['hits'][0]; print(h['at'],h['steps'],h['r4'],h['r5'],h['pr'],h['sp'])" $F/model-base.jsonl "$1"; }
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
# 3. The 41 early-SDK programs at their start-up call; the table; who writes each changed word.
python3 -I $E/run_set.py "$G" "$B/emu" "$B/route_steps" "$B/nesting_roles" $F/model-base.jsonl \
  docs/evidence/cdda-early-sdk-2026-12-12/outputs/inputs.txt "$OUT/dumps" 4 > "$OUT/out/set.jsonl"
python3 -I $E/tally.py "$OUT/out/set.jsonl" > "$OUT/out/tally.txt"
python3 -I $E/writers.py "$G" "$B/emu" "$OUT/out/set.jsonl" > "$OUT/out/writers.txt"
for f in set.jsonl tally.txt writers.txt; do same $f; done
# 4. The nesting mode's parts in four files (CART, Super Speed Racing, Wetrix+ (U), Monaco Grand Prix (US): the
#    reviewed nesting install), and in CART's memory at the call; then every one of the 426 files.
{
for g in 455-MK-51007-CART-RACING 1280-HDR-0013-SUPER-SPEED-RACING 1444-T8111N-WETRIXPLUS 752-17701N-MONACO-GRAND-PRIX; do
  echo "== $g, file"; "$B/nesting_roles" "$G/$g/$(prog $g)"; done
g=455-MK-51007-CART-RACING; set -- $(hit $g); P="$G/$g/$(prog $g)"
EMU_DUMP="$OUT/dumps/m.bin" "$B/emu" "$G/$g/IP.BIN" "$P" $(($2+16)) $1 1 > /dev/null 2>&1
echo "== $g, memory at the start-up call"; "$B/nesting_roles" "$P" "$OUT/dumps/m.bin"; rm -f "$OUT/dumps/m.bin"
} > "$OUT/out/nesting-roles.txt"
python3 -I $E/static_all.py "$G" "$B/nesting_roles" > "$OUT/out/static-all.txt"
for f in nesting-roles.txt static-all.txt; do same $f; done
# 5. The prototype against production at every program's start-up call the model reaches.
python3 -I $E/run_set.py "$G" "$B/emu" "$B/route_steps" "$B/nesting_roles" $F/model-base.jsonl all "$OUT/dumps" 4 \
  "$B/route_steps_proto" "$B/route_steps_off" "$B/route_steps_proto_off" > "$OUT/out/all.jsonl"
python3 -I $E/compare.py "$OUT/out/all.jsonl" > "$OUT/out/compare.txt"
for f in all.jsonl compare.txt; do same $f; done
cd "$OUT/out" && sha256sum moment.txt set.jsonl tally.txt writers.txt nesting-roles.txt static-all.txt all.jsonl compare.txt
