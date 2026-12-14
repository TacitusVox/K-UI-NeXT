#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1, console result of 14 December 2026: the diagnosis of Vigilante 8's stop (fault code 5).
# Host only. Every command behind ../diagnosis.md, with the round's own tools: the round 1 spec's record dump
# (dump_records.sh), step 0's stage defines (stage_defs_host.txt) and the start-up model step 0 used
# (make_emu_r3s.py's chain, generated source SHA-256 8d18426024ec7d60a2fe383b222a93d3bc4d86a1c5153febd2c7c433e6f3bb63).
#
# The owner's programs are read in place (python3 -I, and the compiled tools given their paths). The model's
# memory dumps hold program bytes: they stay in WORK and are deleted at the end. OUT receives ids, addresses,
# values and counts only.
#
# usage: B2_CORPUS=<scratch>/cdaudio-20nov run.sh WORK OUT        (LONG=1 also runs the 1.5-billion-step run)
# WORK: an empty scratch folder outside the corpus. About two minutes here; LONG=1 adds the long run.
set -euo pipefail
: "${B2_CORPUS:?set B2_CORPUS to the corpus folder (games/ and library.json)}"
HERE=$(cd "$(dirname "$0")" && pwd)
R=$(git -C "$HERE" rev-parse --show-toplevel)
W=$(readlink -f "$1"); OUT=$(readlink -f "$2"); G="$B2_CORPUS/games"
EV="$R/docs/evidence"
mkdir -p "$W/tree" "$W/bin" "$W/d" "$W/raw" "$OUT"

# The delivered tree (K-UI e3690f642191 and the reader 005d600b1889 were built from it).
git -C "$R" archive e3690f64 src include tests | tar -x -C "$W/tree"
SD="$(cat "$EV/cdda-f1-later-round-1-step0/stage_defs_host.txt")"
CORE=src/core

# K-UI's records of the four rows, as the round's check 4 wrote them (rec.1 1232, rec.2 1233, rec.3 1399, rec.4 1400).
bash "$EV/cdda-f1-later-round-1-spec/dump_records.sh" "$W/tree" \
  "$EV/cdda-f1-later-round-1/retail-native-cdda-005d600b1889.kui" "$W/rec" 1399 1400 1232 1233
cp "$W/rec/rows.jsonl" "$OUT/records.jsonl"

# The tools, compiled from the delivered tree with the CD music reader's stage defines (KUI_NATIVE_ZERO_TAIL on).
( cd "$W/tree" &&
  cc -std=c11 -O2 -w $SD -I include -I $CORE "$HERE/lockcheck.c" $CORE/vmu_native_resolution_cache.c \
    $CORE/vmu_native_heap.c $CORE/vmu_native_program.c $CORE/vmu_native_discovery.c $CORE/vmu_native_runtime.c \
    $CORE/vmu_native_live.c $CORE/vmu_native_stage_placement.c $CORE/hash.c $CORE/data.c \
    $CORE/native_sdk_sci_family.c $CORE/vmu_native_exit.c $CORE/vmu_native_patch.c $CORE/vmu_native_layout.c \
    "$EV/cdda-groups-b-d-after-e1/stub.c" -o "$W/bin/lockcheck" &&
  cc -std=c11 -O2 -w $SD -I include -I $CORE "$HERE/drivers426.c" $CORE/vmu_native_program.c \
    $CORE/vmu_native_discovery.c $CORE/vmu_native_layout.c $CORE/vmu_native_heap.c $CORE/vmu_native_exit.c \
    $CORE/vmu_native_patch.c $CORE/hash.c $CORE/data.c $CORE/native_sdk_sci_family.c \
    "$EV/cdda-groups-b-d-after-e1/stub.c" -o "$W/bin/drivers426" )

# The start-up model, generated as step 0 generated it.
python3 -I "$EV/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py" "$EV/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py" \
  "$EV/cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py" \
  "$EV/cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py" "$EV/cdda-f1-study-2026-12-11/emu.c" \
  "$W/bin/emu_r3s.c"
echo "8d18426024ec7d60a2fe383b222a93d3bc4d86a1c5153febd2c7c433e6f3bb63  $W/bin/emu_r3s.c" | sha256sum -c -
cc -O2 -w "$W/bin/emu_r3s.c" -o "$W/bin/emu_r3s"
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000
V8E=1399-T13002D-VIGILANTE-8-SECOND-OFFENSE; V8U=1400-T13002N-VIGILANTE-8-SECOND-OFFENSE
SWE=1232-T13010D-05-STAR-WARS-DEMOLITION; SWU=1233-T23003N-STAR-WARS-DEMOLITION
DME=206-T8120D-50-DAVE-MIRRA-FREESTYLE-BMX; DMU=207-T-8120N-DAVE-MIRRA-FREESTYLE-BMX
# model NAME PROGRAM WATCH DUMP(0 for none) MAXSTEPS BREAKS [AFTER]
model() {
  local name=$1 p=$2 watch=$3 dump=$4; shift 4
  local env=(EMU_HW="$HW")
  [ "$watch" != 0 ] && env+=(EMU_WATCH="$watch")
  [ "$dump" != 0 ] && env+=(EMU_DUMP="$W/d/$dump")
  env "${env[@]}" "$W/bin/emu_r3s" "$G/$p/IP.BIN" "$G/$p/1ST_READ.BIN" "$@" > "$OUT/model-$name.json" 2> "$OUT/model-$name.err"
}
# Vigilante 8 (PAL): at the heap initializer's entry (step 0's first dump), and just after the Maple initializer's
# call returns (8C05BAF6); the lock cell 0C0305F8 and the manager cell 0C33475C watched.
model 1399-entry "$V8E" 0c0305f8,0c33475c 1399.entry 60000000 8c033adc 1
model 1399-maple "$V8E" 0c0305f8,0c33475c 1399.maple 1500000000 8c05baf6 1
model 1400-maple "$V8U" 0c0305f8 1400.maple 1500000000 8c05baf6 1
# Star Wars Demolition: just after the Maple initializer's call returns; its lock cell 0C02AFA8 watched.
model 1232-maple "$SWE" 0c02afa8 1232.maple 1500000000 8c0c08b8 1
model 1233-maple "$SWU" 0c02afa8 1233.maple 1500000000 8c0c0c58 1
# Dave Mirra: just after the Maple initializer's call returns; its lock cell 0C04F8C8 watched (no dump).
model 206-maple "$DME" 0c04f8c8 0 1500000000 8c145744 1
model 207-maple "$DMU" 0c04f8c8 0 1500000000 8c14b884 1
# Vigilante 8 (PAL), the long run: the wrapper, the driver's initializer and its submit routine, 1.5 billion steps.
if [ "${LONG:-0}" = 1 ]; then model 1399-submit "$V8E" 0 0 1500000000 8c03c0d8,8c03bb9c,8c03a96c; fi

# The worker's first-submission proof on the model's memory (the lease payload is the record's pool + 0x20).
"$W/bin/lockcheck" "$G/$V8E/1ST_READ.BIN" "$W/rec/rec.3" "$W/d/1399.entry" 8C34E1E0 > "$OUT/lock-1399-entry.json"
"$W/bin/lockcheck" "$G/$V8E/1ST_READ.BIN" "$W/rec/rec.3" "$W/d/1399.maple" 8C34E1E0 > "$OUT/lock-1399-maple.json"
"$W/bin/lockcheck" "$G/$V8U/1ST_READ.BIN" "$W/rec/rec.4" "$W/d/1400.maple" 8C34DEC0 > "$OUT/lock-1400-maple.json"
"$W/bin/lockcheck" "$G/$SWE/1ST_READ.BIN" "$W/rec/rec.1" "$W/d/1232.maple" 8C392BE0 > "$OUT/lock-1232-maple.json"
"$W/bin/lockcheck" "$G/$SWU/1ST_READ.BIN" "$W/rec/rec.2" "$W/d/1233.maple" 8C392FA0 > "$OUT/lock-1233-maple.json"

# The census over the 426: K-UI's driver discovery, the lock normalizers, their start-up forms, the wrapper form,
# and the lock cell's word in the file for the programs this diagnosis names.
python3 -I -c "
import sys;sys.path.insert(0,sys.argv[1]);import corpus
c=corpus.load()
for i in sorted(c): print(c[i]['path'])" "$EV/cdda-b2-study-2026-12-05" > "$W/raw/paths426.txt"
xargs -d '\n' "$W/bin/drivers426" < "$W/raw/paths426.txt" > "$W/raw/drivers426.jsonl"
python3 -I "$HERE/normscan.py" < "$W/raw/drivers426.jsonl" > "$OUT/normalizers.jsonl"
python3 -I "$HERE/startform.py" "$W/raw/paths426.txt" < "$OUT/normalizers.jsonl" > "$OUT/startform.jsonl"
python3 -I "$HERE/wrapform.py" "$W/raw/drivers426.jsonl" "$OUT/normalizers.jsonl" 1399 1400 780 206 207 > "$OUT/wrapform.jsonl"
python3 -I "$HERE/lockwords.py" "$W/raw/drivers426.jsonl" "$OUT/normalizers.jsonl" \
  1232 1233 1398 1399 1400 206 207 425 1284 1285 681 682 780 > "$OUT/lockwords.jsonl"
python3 -I "$HERE/between.py" "$W/raw/drivers426.jsonl" "$OUT/normalizers.jsonl" \
  1398 1399 1400 780 1232 1233 681 682 > "$OUT/between.jsonl"
sed "s#\"path\":\"$G/#\"path\":\"<games>/#" "$W/raw/drivers426.jsonl" > "$OUT/drivers426.jsonl"
# Family-2 programs with a P2 store that the CD music route admits, from the round's own check 4 outputs.
python3 -I "$HERE/routejoin.py" "$OUT/normalizers.jsonl" "$EV/cdda-f1-later-round-1/outputs/check4-route-c5-bit26.jsonl" \
  "$EV/cdda-f1-later-round-1/outputs/check4-route-base.jsonl" > "$OUT/routejoin.jsonl"

# The inputs, by SHA-256 (programs by corpus id).
{
  echo "tree: git archive e3690f64 src include tests"
  ( cd "$R" && sha256sum docs/evidence/cdda-f1-later-round-1/retail-native-cdda-005d600b1889.kui \
      docs/evidence/cdda-f1-later-round-1-step0/stage_defs_host.txt docs/evidence/cdda-groups-b-d-after-e1/stub.c )
  ( cd "$B2_CORPUS" && sha256sum library.json | sed 's#  #  <corpus>/#' )
  ( cd "$G" && for p in "$V8E" "$V8U" "$SWE" "$SWU" "$DME" "$DMU" 780-T-9706D-50-NBA-SHOWTIME-NBA-ON-NBC; do
      sha256sum "$p/1ST_READ.BIN" "$p/IP.BIN"; done | sed 's#  #  <games>/#' )
  echo "426 paths read by the census: $(wc -l < "$W/raw/paths426.txt")"
} > "$OUT/inputs.txt"

# The dumps hold program bytes: delete them.
for d in 1399.entry 1399.maple 1400.maple 1232.maple 1233.maple; do rm -f "${W:?}/d/${d:?}"; done
