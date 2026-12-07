#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Unreal Tournament study (docs/cdda-unreal-study.md): K-UI's admission check (the A2 sweep) on UTDC.BIN, the PAL
# game and the US launcher, as built and with the experiment's two heap rules lifted (heap-exp.diff, env UT_EXP=1).
# usage: run.sh UTDC.BIN PAL_1ST_READ.BIN US_LAUNCHER_1ST_READ.BIN SCRATCH   (the owner's files; never committed)
set -e
U=$1; P=$2; L=$3; S=$4; R=$(cd "$(dirname "$0")/../../.." && pwd); E=$R/docs/evidence/cdda-unreal-study
cd $R
DEF="-DKUI_NATIVE_READAHEAD=1 -DKUI_NATIVE_GENERAL_LEAN_LAYOUT=1 -DKUI_NATIVE_SPLIT_CONTROLLER_GENERAL=1 \
 -DKUI_NATIVE_SPLIT_CONTROLLER_ISOLATION=1 -DKUI_NATIVE_RA_TICK_OFF_ISOLATION=1 -DKUI_NATIVE_DUAL_READERS=1 \
 -DKUI_VMU_NATIVE_CACHED_CODE=1 -DKUI_VMU_NATIVE_PERSISTENT_PROBE=1 -DKUI_NATIVE_BACKGROUND_COMPACT=1 \
 -DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_DATA_WORD_PROOF=1"
REST="src/core/vmu_native_program.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c \
 src/core/vmu_native_runtime.c src/core/vmu_native_stage_placement.c \
 src/core/hash.c src/core/data.c src/core/vmu_native_exit.c src/core/vmu_native_resolution_cache.c \
 src/core/vmu_native_patch.c"
mkdir -p $S/ut-study; cp src/core/vmu_native_heap.c $S/ut-study/heap_exp.c
(cd $S/ut-study && patch -s heap_exp.c < $E/heap-exp.diff)
cc -std=c11 -O2 -Wall $DEF -I include -I src/core docs/evidence/cdda-a2/sweep_a2.c $REST src/core/vmu_native_heap.c -o $S/ut-study/sweep
cc -std=c11 -O2 -Wall $DEF -I include -I src/core docs/evidence/cdda-a2/sweep_a2.c $REST $S/ut-study/heap_exp.c -o $S/ut-study/sweep_exp
{ for f in "UTDC.BIN $U" "PAL 1ST_READ.BIN $P" "US launcher 1ST_READ.BIN $L"; do set -- $f; p=${@: -1}
    echo "== ${f% *}, sha256 $(sha256sum "$p" | cut -c1-64)"
    echo "as built:      $($S/ut-study/sweep "$p" 8cec5ae8 8ced3728)"
    echo "rules lifted:  $(UT_EXP=1 $S/ut-study/sweep_exp "$p" 8cec5ae8 8ced3728)"; done; } > $E/sweep.txt
python3 -I $E/ut_probe.py "$U" > $E/probe.txt
cat $E/sweep.txt $E/probe.txt
