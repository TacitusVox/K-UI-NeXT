#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# E/F sizing study (docs/cdda-ef-sizing-study.md): every output of this folder again, from the repository
# and the owner's 426 startup programs. Host only. Run from the repository's root:
#   sh docs/evidence/cdda-ef-sizing-2026-12-09/rerun.sh GAMES_DIR WORK
# GAMES_DIR holds <corpus id>/<boot file> as named in cd-audio-corpus-2026-11-20/games.json (the bundle's
# games/ folder). WORK is an empty scratch folder outside the repository; the outputs land there.
set -eu
GD=$1; W=$2
EV=docs/evidence/cdda-ef-sizing-2026-12-09
GJ=docs/evidence/cd-audio-corpus-2026-11-20/games.json
DEF="-DKUI_NATIVE_READAHEAD=1 -DKUI_NATIVE_GENERAL_LEAN_LAYOUT=1 -DKUI_NATIVE_SPLIT_CONTROLLER_GENERAL=1
 -DKUI_NATIVE_SPLIT_CONTROLLER_ISOLATION=1 -DKUI_NATIVE_RA_TICK_OFF_ISOLATION=1 -DKUI_NATIVE_DUAL_READERS=1
 -DKUI_VMU_NATIVE_CACHED_CODE=1 -DKUI_VMU_NATIVE_PERSISTENT_PROBE=1 -DKUI_NATIVE_BACKGROUND_COMPACT=1
 -DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_DATA_WORD_PROOF=1 -DKUI_NATIVE_LAYOUT_RULES=1"
CORE="src/core/vmu_native_discovery.c src/core/vmu_native_runtime.c src/core/vmu_native_stage_placement.c
 src/core/hash.c src/core/data.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/vmu_native_program.c
 src/core/vmu_native_layout.c"
SCI=src/core/native_sdk_sci_family.c
CACHE=src/core/vmu_native_resolution_cache.c
# The CD music reader's stage end, as round A2's sweep (cdda-a2/sweep_a2.txt): d1_gates' argument.
CDDA_END=8ced3728
mkdir -p "$W"
# Why each program is refused: traced copies of the heap and SCI finders.
python3 -I $EV/make_traced.py "$W/traced" .
cc -std=c11 -O2 -w $DEF -I "$W/traced" -I include -I src/core $EV/why_ef.c "$W/traced/sci_traced.c" $CORE $CACHE \
   -o "$W/why_ef"
python3 -I $EV/run.py "$W/why_ef" $GJ "$GD" "$W/why.json"
# Trial 1: the second allocator build.
python3 -I $EV/make_v2_trial.py "$W/v2" .
cc -std=c11 -O2 -w $DEF -I "$W/v2" -I include -I src/core "$W/v2/d1_gates_v2.c" $CORE $SCI "$W/v2/vmu_native_heap.c" \
   "$W/v2/vmu_native_resolution_cache.c" -o "$W/d1_gates_v2"
python3 -I $EV/run.py "$W/d1_gates_v2" $GJ "$GD" "$W/v2-trial.json" $CDDA_END
# Trial 2: the lenient start-up call model (an upper bound).
python3 -I $EV/make_lenient_trial.py "$W/len" .
cc -std=c11 -O2 -w $DEF -I "$W/len" -I include -I src/core docs/evidence/cdda-d1-round/d1_gates.c $CORE $SCI $CACHE \
   "$W/len/vmu_native_heap.c" -o "$W/d1_gates_len"
python3 -I $EV/run.py "$W/d1_gates_len" $GJ "$GD" "$W/lenient.json" $CDDA_END
# Every gate but the start-up call, and the proved calls per slot (both on trial 1's scanner).
cc -std=c11 -O2 -w $DEF -I "$W/v2" -I include -I src/core $EV/after_call.c $CORE $SCI $CACHE -o "$W/after_call"
python3 -I $EV/run.py "$W/after_call" $GJ "$GD" "$W/after-call.json"
cc -std=c11 -O2 -w $DEF -I "$W/v2" -I include -I src/core $EV/e4_calls.c $CORE $SCI $CACHE -o "$W/e4_calls"
python3 -I $EV/run.py "$W/e4_calls" $GJ "$GD" "$W/e4-calls.json"
# The tally (writes subsets.json beside the outputs).
python3 -I $EV/sizing.py "$(pwd)" "$GD" "$W" > "$W/tally.txt"
cd "$W" && sha256sum why.json v2-trial.json lenient.json after-call.json e4-calls.json subsets.json tally.txt
