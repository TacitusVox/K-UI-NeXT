#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Builds this study's host programs from the two trees of trees.sh, each core file with the KUI_ switches that K-UI's own
# make line gives it (the B2 study's build.sh, cut to what this study needs). usage: build.sh SCRATCH   (into SCRATCH/h)
#   from base: layout_steps (which step refuses), admit (K-UI's launch proof today), replay (reads a record back)
#   from rows: admit_rows (the same proof with rules D17 and D18), records (the whole launch record), bind (the live check)
set -e
S=$(readlink -f "${1:?usage: build.sh SCRATCH}"); H=$(cd "$(dirname "$0")" && pwd); mkdir -p "$S/h"
SRC="vmu_native_program vmu_native_cache_seed vmu_native_discovery vmu_native_layout vmu_native_heap vmu_native_exit vmu_native_patch native_sdk_sci_family vmu_native_discovery_pd109 vmu_native_discovery_pd107 hash data native_scan_index"
CC="cc -std=c11 -O1 -w -I include -I src/core"
for t in base rows; do
  O=$S/h/$t; mkdir -p "$O"; cd "$S/$t"
  ( source .deps/kos/environ.sh >/dev/null 2>&1; make -n -B -f Makefile.dc BUILD_ID=000000000000 \
      $(for s in $SRC vmu_native_resolution_cache; do echo build/dc/src/core/$s.o; done) ) > "$O/lines.txt" 2>/dev/null
  sw() { grep -E " -c src/core/$1\.c " "$O/lines.txt" | head -1 | tr ' ' '\n' | grep -E '^-DKUI_' | grep -v KUI_BUILD_ID | tr '\n' ' '; }
  for s in $SRC vmu_native_resolution_cache; do $CC $(sw $s) -c src/core/$s.c -o "$O/$s.o"; done
  OBJ=$(for s in $SRC; do echo "$O/$s.o"; done); X=$(sw vmu_native_resolution_cache); B=docs/evidence/cdda-b2-seven-games-study
  if [ $t = base ]; then
    python3 -I $B/layout_trace.py src/core/vmu_native_layout.c > "$O/layout_traced.c"
    $CC $(sw vmu_native_layout) -I "$O" $B/layout_steps.c $(echo "$OBJ" | grep -v vmu_native_layout) "$O/vmu_native_resolution_cache.o" -o "$S/h/layout_steps"
    $CC $X $B/admit.c $OBJ -o "$S/h/admit"
    $CC $X "$H/records.c" src/core/vmu_native_stage_placement.c $OBJ -o "$S/h/replay"
  else
    $CC $X $B/admit.c $OBJ -o "$S/h/admit_rows"
    $CC $X "$H/records.c" src/core/vmu_native_stage_placement.c $OBJ -o "$S/h/records"
    $CC $X "$H/bind.c" $OBJ -o "$S/h/bind"
  fi
done
ls "$S/h"
