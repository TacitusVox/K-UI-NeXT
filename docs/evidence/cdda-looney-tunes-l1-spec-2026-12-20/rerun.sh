#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Reruns docs/cdda-looney-tunes-l1-spec.md's host reads and the model into a
# new folder and compares them with outputs/. Builds nothing for delivery and
# runs nothing on a console.
# usage, from the repository root:
#   LT=FOLDER B2_CORPUS=BUNDLE bash docs/evidence/cdda-looney-tunes-l1-spec-2026-12-20/rerun.sh OUT
# FOLDER: the folder holding Looney Tunes Space Race's IP.BIN, 1ST_READ.BIN and
# SPACERACE.BIN, read in place. BUNDLE: the owner's corpus bundle (games/<id>/...),
# read in place. OUT: a new folder (the model's build and raw runs go in OUT/model).
set -euo pipefail
R=$(git rev-parse --show-toplevel); H=$R/docs/evidence/cdda-looney-tunes-l1-spec-2026-12-20
L=${LT:?}; C=${B2_CORPUS:?}; mkdir -p "$1/model"; OUT=$(readlink -f "$1")
cd "$R"
python3 -I -B "$H/l1_reads.py" "$L" > "$OUT/l1-reads.txt"
python3 -I -B "$H/keys.py" "$C/games" "$R/docs/evidence/cd-audio-corpus-2026-11-20/games.json" "$OUT/keys.txt"
cc -std=c11 -O1 -w -Iinclude "$H/extent.c" src/core/vmu_native_program.c src/core/vmu_native_heap.c \
  src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/native_scan_index.c src/core/hash.c \
  src/core/data.c -o "$OUT/model/extent"
"$OUT/model/extent" "$L/SPACERACE.BIN" > "$OUT/extent.txt"
for f in include/kui/game_vga_catalog.inc include/kui/game_tv60_catalog.inc include/kui/game_low_keep_catalog.inc \
         include/kui/game_port_split_catalog.inc include/kui/game_memory_fit_catalog.inc; do
  printf '%s: %s lines name T15108D or BDDED551\n' "$f" "$(grep -c -i -e T15108D -e bdded551 "$f" || true)"
done > "$OUT/catalogs.txt"
# model_l1.sh writes its summary into outputs/; keep a copy of the committed one to compare.
cp "$H/outputs/model.txt" "$OUT/model/committed-model.txt"
bash "$H/model_l1.sh" "$L" "$OUT/model" > /dev/null
cp "$H/outputs/model.txt" "$OUT/model.txt"
cp "$OUT/model/committed-model.txt" "$H/outputs/model.txt"
for f in l1-reads keys extent catalogs model; do
  if cmp -s "$OUT/$f.txt" "$H/outputs/$f.txt"; then echo "$f.txt: same"; else echo "$f.txt: DIFFERS"; fi
done
