#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 round 1 (host only): build the checks' host tools from the production sources into OUT (a scratch
# folder; never the repository). docs/cdda-f1-pool-table.md 7.6, checks 2 and 7.
#   table        table.c: the compiled start-up pool table, and the table's two rules on programs
#   g3_prod      docs/evidence/cdda-bd-round/bd_gates3.c (K-UI's record path without the rows' flag)
#   g3_rows_off  the study's proto/rows_gates.c on the production sources, the flag not asked
#   g3_rows      the same, the flag asked (-DF1_ROWS=1: the production KUI_VMU_NATIVE_RESOLUTION_START_ROWS)
#   admits       the study's proto/admits.c: K-UI's reader-admission check on a record, against a packaged reader
#   stage_replay the study's proto/stage_replay.c: the production sources with the installed CD music reader's
#                stage defines (proto/stage_defs_host.txt)
# The study's proto/build.sh built g3_rows_off and g3_rows from make_rows_proto.py's copies; here they are the
# production files, as 7.6 check 7 asks. Run from the repository root. usage: bash .../build.sh OUT
set -e
E=docs/evidence/cdda-f1-study-2026-12-11; B=docs/evidence/cdda-groups-b-d-after-e1; F=docs/evidence/cdda-f1-round-1
O=${1:?usage: build.sh OUT}; mkdir -p $O
python3 -I $E/proto/make_coherence_host.py "$(pwd)" $O/coherence_host.inc
DEF="$(cat $B/DEF.txt) -DKUI_NATIVE_LAYOUT_UNALIGNED_ALLOWED=1"
REST="src/core/vmu_native_program.c src/core/vmu_native_discovery.c src/core/vmu_native_runtime.c
 src/core/vmu_native_stage_placement.c src/core/hash.c src/core/data.c src/core/native_sdk_sci_family.c
 src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/vmu_native_layout.c"
cc -std=c11 -O2 -w $DEF -I include -I src/core $F/table.c $REST $B/stub.c -o $O/table
cc -std=c11 -O2 -w $DEF -DBD_UNALIGNED=1 -I include -I src/core docs/evidence/cdda-bd-round/bd_gates3.c \
  src/core/vmu_native_resolution_cache.c src/core/vmu_native_heap.c $REST $B/stub.c -o $O/g3_prod
for v in "g3_rows_off" "g3_rows -DF1_ROWS=1"; do set -- $v
  cc -std=c11 -O2 -w $DEF -DBD_UNALIGNED=1 $2 -I include -I src/core $E/proto/rows_gates.c \
    src/core/vmu_native_resolution_cache.c src/core/vmu_native_heap.c $REST $B/stub.c -o $O/$1
done
cc -std=c11 -O2 -w $(cat $E/proto/stage_defs_host.txt) -I $O -I include -I src/core $E/proto/stage_replay.c \
  src/core/vmu_native_resolution_cache.c src/core/vmu_native_heap.c src/core/vmu_native_heap_budget.c $REST \
  $B/stub.c -o $O/stage_replay
cc -std=c11 -O2 -w $DEF -I include -I src/core $E/proto/admits.c \
  src/core/vmu_native_resolution_cache.c src/core/vmu_native_heap.c $REST $B/stub.c -o $O/admits
echo built: $(ls $O | tr '\n' ' ')
