#!/bin/bash
# Compare the host-preprocessed text of each step-0 source under step 0's switch set and under the
# switches the K-UI build gave that object (from its make log). Usage: ppcmp.sh TREE MAKELOG STEP0LOG OUT
set -e
T=$(readlink -f $1); ML=$(readlink -f $2); S0=$(readlink -f $3); mkdir -p "$4"; O=$(readlink -f $4)
STEP0=$(grep '^switches' "$S0" | sed 's/switches: //')
for f in src/core/vmu_native_program.c src/core/vmu_native_cache_seed.c src/core/vmu_native_resolution_cache.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c src/core/native_scan_index.c src/core/hash.c src/core/data.c; do
  P=$(grep -E " $f( |$)" "$ML" | head -1 | tr ' ' '\n' | grep -E '^-D' | grep -v KUI_BUILD_ID | grep -v CDDA_MANIFEST | tr '\n' ' ')
  n=$(basename $f .c)
  (cd "$T" && cc -E -P -std=c11 -I include -I src/loader $P "$f" > "$O/$n.prod.i" 2>/dev/null) || echo "prod pp failed $f"
  (cd "$T" && cc -E -P -std=c11 -I include -I src/loader $STEP0 "$f" > "$O/$n.step0.i" 2>/dev/null) || echo "step0 pp failed $f"
  if cmp -s "$O/$n.prod.i" "$O/$n.step0.i"; then echo "same  $f"; else echo "DIFF  $f ($(diff "$O/$n.prod.i" "$O/$n.step0.i" | grep -c '^[<>]') lines)"; fi
done
