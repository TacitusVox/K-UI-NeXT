#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Early-SDK study (docs/cdda-early-sdk-study.md): rebuild the three host harnesses and rerun every count.
# usage: sh docs/evidence/cdda-early-sdk-2026-12-12/rerun.sh BUNDLE OUT
#   BUNDLE: the unpacked CD-audio bundle of 20 November (the folder with library.json and games/).
#   OUT: an empty scratch folder outside the repository.
# Run from the repository root. The programs are read in place; nothing of theirs is written to OUT except
# ids, addresses, opcodes of a few words, counts and hashes. Prints the SHA-256 of each output.
set -eu
BUNDLE=$1
OUT=$2
E=docs/evidence/cdda-early-sdk-2026-12-12
DEF=$(cat docs/evidence/cdda-groups-b-d-after-e1/DEF.txt)
SRC="src/core/vmu_native_resolution_cache.c src/core/vmu_native_heap.c src/core/vmu_native_program.c
 src/core/vmu_native_discovery.c src/core/vmu_native_runtime.c src/core/vmu_native_stage_placement.c
 src/core/hash.c src/core/data.c src/core/native_sdk_sci_family.c src/core/vmu_native_exit.c
 src/core/vmu_native_patch.c src/core/vmu_native_layout.c docs/evidence/cdda-groups-b-d-after-e1/stub.c"
mkdir -p "$OUT/bin"
# 1. Today's launch check (the F-1 study's production harness, round-3 configuration).
cc -std=c11 -O2 -w $DEF -DKUI_NATIVE_LAYOUT_UNALIGNED_ALLOWED=1 -DBD_UNALIGNED=1 -DF1_ROWS=1 -I include -I src/core \
  docs/evidence/cdda-f1-study-2026-12-11/proto/rows_gates.c $SRC -o "$OUT/bin/g3_rows"
python3 -I docs/evidence/cdda-groups-b-d-after-e1/run_all.py "$(pwd)" "$BUNDLE" "$OUT/bin/g3_rows" \
  "$OUT/rows.json" 1ff 8ced55a8
python3 -I -c '
import json, sys
rows = json.load(open(sys.argv[1]))
keep = ("record", "overlap", "small", "meets_stage", "sci", "heap", "call", "release", "driver", "rule_layout")
json.dump({k: {"tracks": r["tracks"], "gates": {x: r["gates"].get(x) for x in keep}} for k, r in rows.items()},
          open(sys.argv[2], "w"), indent=1, sort_keys=True)' "$OUT/rows.json" "$OUT/rows-gates.json"
# 2. The card-interrupt table and the controller driver, read in the programs.
python3 -I $E/sci_survey.py "$BUNDLE/games" "$OUT/sci.json"
python3 -I $E/driver_survey.py "$BUNDLE/games" "$OUT/driver.json"
python3 -I $E/field_uses.py "$BUNDLE/games" "$OUT/driver.json" > "$OUT/field_uses.txt"
python3 -I $E/inputs.py "$BUNDLE/games" "$OUT/driver.json" > "$OUT/inputs.txt"
# 3. Today's layout parts on the early driver (production code included whole).
cc -std=c11 -O2 -Wall -Wno-unused-function $DEF -I include -I src/core $E/layout_parts.c \
  src/core/vmu_native_discovery.c src/core/hash.c src/core/data.c src/core/vmu_native_program.c \
  src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c \
  docs/evidence/cdda-groups-b-d-after-e1/stub.c -o "$OUT/bin/layout_parts"
python3 -I $E/layout_run.py "$BUNDLE/games" "$OUT/bin/layout_parts" "$OUT/driver.json" "$OUT/layout.json"
# 4. Where each would land (production gates with the study's windows).
cc -std=c11 -O2 -Wall -Wno-unused-function $DEF -I include -I src/core $E/landing.c $SRC -o "$OUT/bin/landing"
python3 -I $E/landing_run.py "$BUNDLE/games" "$OUT/bin/landing" "$OUT/driver.json" 1ff 8ced55a8 "$OUT/landing.json"
# 5. The tally.
python3 -I $E/tally.py "$OUT/rows-gates.json" "$OUT/sci.json" "$OUT/driver.json" "$OUT/landing.json" \
  "$OUT/layout.json" > "$OUT/tally.txt"
cd "$OUT" && sha256sum inputs.txt rows-gates.json sci.json driver.json field_uses.txt layout.json landing.json tally.txt
