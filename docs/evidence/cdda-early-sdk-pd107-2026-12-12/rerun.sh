#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# pd 1.07 study (docs/cdda-early-sdk-pd107-study.md): rebuild the two host harnesses and rerun every count.
# usage: sh docs/evidence/cdda-early-sdk-pd107-2026-12-12/rerun.sh BUNDLE OUT
#   BUNDLE: the unpacked CD-audio bundle of 20 November (the folder with games/).
#   OUT: an empty scratch folder outside the repository.
# Run from the repository root. The programs are read in place, only by python3 -I and by the two harnesses;
# nothing of theirs is written to OUT except ids, addresses, opcodes of single words, counts and hashes.
# The harnesses are host builds of production sources, not console builds. Prints the SHA-256 of each output.
set -eu
BUNDLE=$1
OUT=$2
E=docs/evidence/cdda-early-sdk-pd107-2026-12-12
DEF=$(cat docs/evidence/cdda-groups-b-d-after-e1/DEF.txt)
mkdir -p "$OUT/bin" "$OUT/gen"
# 1. The card-interrupt table (question 1).
python3 -I $E/sci107.py "$BUNDLE/games" "$OUT/sci107.json" > "$OUT/sci107.txt"
# 2. The driver (question 2) and two of today's layout steps on it (production code included whole).
python3 -I $E/drv107.py "$BUNDLE/games" "$OUT/drv107.json" > "$OUT/drv107.txt"
cc -std=c11 -O2 -Wall -Wno-unused-function $DEF -I include -I src/core $E/layout107.c \
  src/core/vmu_native_discovery.c src/core/hash.c src/core/data.c src/core/vmu_native_program.c \
  src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c \
  docs/evidence/cdda-groups-b-d-after-e1/stub.c -o "$OUT/bin/layout107"
python3 -I $E/layout107_run.py "$BUNDLE/games" "$OUT/bin/layout107" "$OUT/drv107.json" "$OUT/layout107.json" \
  > "$OUT/layout107.txt"
# 3. The allocator (question 3) and the exits.
python3 -I $E/heap101.py "$BUNDLE/games" "$OUT/sci107.json" "$OUT/heap101.json" > "$OUT/heap101.txt"
python3 -I $E/exit107.py "$BUNDLE/games" "$OUT/exit107.json" > "$OUT/exit107.txt"
# 4. Where each would land (question 4): production gates, with the allocator design applied to a copy of
#    src/core/vmu_native_heap.c (heap_design.diff shows the three edits).
python3 -I $E/design_heap.py "$(pwd)" "$OUT/gen"
cc -std=c11 -O2 -Wall -Wno-unused-function $DEF -I "$OUT/gen" -I include -I src/core $E/landing107.c \
  src/core/vmu_native_resolution_cache.c src/core/vmu_native_program.c src/core/vmu_native_discovery.c \
  src/core/vmu_native_runtime.c src/core/vmu_native_stage_placement.c src/core/hash.c src/core/data.c \
  src/core/native_sdk_sci_family.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c \
  src/core/vmu_native_layout.c docs/evidence/cdda-groups-b-d-after-e1/stub.c -o "$OUT/bin/landing107"
python3 -I $E/landing107_run.py "$BUNDLE/games" "$OUT/bin/landing107" "$OUT/drv107.json" "$OUT/heap101.json" \
  "$OUT/exit107.json" 1ff 8ced59e8 "$OUT/landing107.json" > "$OUT/landing107.txt"
# 5. The tally.
python3 -I $E/tally107.py "$OUT/sci107.json" "$OUT/drv107.json" "$OUT/layout107.json" "$OUT/heap101.json" \
  "$OUT/exit107.json" "$OUT/landing107.json" > "$OUT/tally107.txt"
cp "$OUT/gen/heap_design.diff" "$OUT/heap_design.diff"
cd "$OUT" && sha256sum sci107.json sci107.txt drv107.json drv107.txt layout107.json layout107.txt heap101.json \
  heap101.txt exit107.json exit107.txt heap_design.diff landing107.json tally107.txt
