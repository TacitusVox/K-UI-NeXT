#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 study (host only): build the prototype's host tools into OUT (a scratch folder; never the repository).
#   g3_prod      docs/evidence/cdda-bd-round/bd_gates3.c from the production sources (today's K-UI record path)
#   g3_rows_off  rows_gates.c from make_rows_proto.py's copies, the flag not asked
#   g3_rows      the same, the flag asked (-DF1_ROWS=1)
#   admits       K-UI's reader-admission check on a record, against a packaged reader module
#   stage_replay the production, unpatched sources compiled with the installed CD music reader's stage
#                defines (stage_defs_host.txt: the -D flags of reader 2169b7ca8619's stage compile of
#                src/core/vmu_native_resolution_cache.c, without the three that name linked files or the build)
# Run from the repository root. usage: bash docs/evidence/cdda-f1-study-2026-12-11/proto/build.sh OUT
set -e
E=docs/evidence/cdda-f1-study-2026-12-11; B=docs/evidence/cdda-groups-b-d-after-e1
O=${1:?usage: build.sh OUT}; mkdir -p $O/src
python3 -I $E/proto/make_rows_proto.py "$(pwd)" $E/rows.json $O/src
python3 -I $E/proto/make_coherence_host.py "$(pwd)" $O/coherence_host.inc
DEF="$(cat $B/DEF.txt) -DKUI_NATIVE_LAYOUT_UNALIGNED_ALLOWED=1"
REST="src/core/vmu_native_program.c src/core/vmu_native_discovery.c src/core/vmu_native_runtime.c
 src/core/vmu_native_stage_placement.c src/core/hash.c src/core/data.c src/core/native_sdk_sci_family.c
 src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/vmu_native_layout.c"
cc -std=c11 -O2 -w $DEF -DBD_UNALIGNED=1 -I include -I src/core docs/evidence/cdda-bd-round/bd_gates3.c \
  src/core/vmu_native_resolution_cache.c src/core/vmu_native_heap.c $REST $B/stub.c -o $O/g3_prod
for v in "g3_rows_off" "g3_rows -DF1_ROWS=1"; do set -- $v
  cc -std=c11 -O2 -w $DEF -DBD_UNALIGNED=1 $2 -I $O/src/include -I include -I src/core $E/proto/rows_gates.c \
    $O/src/vmu_native_resolution_cache.c $O/src/vmu_native_heap.c $REST $B/stub.c -o $O/$1
done
cc -std=c11 -O2 -w $(cat $E/proto/stage_defs_host.txt) -I $O -I include -I src/core $E/proto/stage_replay.c \
  src/core/vmu_native_resolution_cache.c src/core/vmu_native_heap.c src/core/vmu_native_heap_budget.c $REST \
  $B/stub.c -o $O/stage_replay
cc -std=c11 -O2 -w $DEF -I include -I src/core $E/proto/admits.c \
  src/core/vmu_native_resolution_cache.c src/core/vmu_native_heap.c $REST $B/stub.c -o $O/admits
echo built: $(ls $O | tr '\n' ' ')
