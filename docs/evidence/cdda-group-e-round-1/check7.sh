#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# CD music group E round 1, check 7, for the record (docs/cdda-group-e-round-1-spec.md 3.6 and 5): whether Re-Volt
# (962 to 964) names its BIOS disc check. A1's reach.sh (docs/evidence/cdda-disc-check-a1-spec/reach.sh) on the
# build's route for the three programs, with its scratch folder under TMPDIR instead of /dev/shm: the route rows from
# round 1b's route_run.sh in TREE with stage.sh's K-UI switches and S5's actual file; the diagnosis's static scan
# (round 3's console diagnosis fn2_reach.py) for the same rows; then A1's entries.c (built from TREE with A1's
# switches) and reach.py. Programs are read in place; ids, addresses and counts only.
# usage: B2_CORPUS=... check7.sh TREE OUTDIR
set -eu
H=$(cd "$(dirname "$0")" && pwd); EV=$(git -C "$H" rev-parse --show-toplevel)/docs/evidence
T=$(readlink -f "$1"); O=$(readlink -f "$2"); : "${B2_CORPUS:?set B2_CORPUS}"
M=$EV/cdda-s5-cached-route-bind/retail-native-cdda-713ffc33dbcf.kui
WP=$(mktemp -d); WN=w; W="$WP/$WN"; mkdir "$W"; trap 'rm -rf "${WP:?}/${WN:?}"; rmdir "${WP:?}"' EXIT
K="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1 -DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1 -DKUI_NATIVE_ZERO_TAIL_MARKS=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED=1 -DKUI_NATIVE_ZERO_TAIL_STORE=1 -DKUI_NATIVE_ENTRY_ROOT=1"
SDP=1 EXTRA_DEF="$K" bash "$EV/cdda-f1-later-round-1b-spec/route_run.sh" "$T" "$M" "$O/check7-route.jsonl" 962 963 964 2> "$O/check7-route.log"
python3 -I "$EV/cdda-f1-later-round-3/console-2026-12-14/diagnosis/fn2_reach.py" "$B2_CORPUS" "$O/check7-route.jsonl" > "$O/check7-fn2.jsonl"
F="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1
 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1
 -DKUI_NATIVE_PD107_RAM_END=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_EARLY_P2_FORM2=1
 -DKUI_NATIVE_LATE_ROUTE=1"
A=$EV/cdda-disc-check-a1-spec
cc -std=c11 -O2 -Wall -Wextra -Werror -I"$T/include" -I"$T/src/loader" $F "$A/entries.c" \
  "$T/src/core/vmu_native_program.c" "$T/src/core/vmu_native_heap.c" "$T/src/core/vmu_native_exit.c" \
  "$T/src/core/vmu_native_patch.c" "$T/src/core/data.c" "$T/src/core/hash.c" -o "$W/entries"
python3 -I "$A/reach.py" "$W/entries" "$B2_CORPUS" "$O/check7-route.jsonl" "$O/check7-fn2.jsonl" \
  "$O/check7-reach.jsonl" > "$O/check7-reach.txt"
cat "$O/check7-reach.txt"
