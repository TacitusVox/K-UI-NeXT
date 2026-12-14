#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# A1 spec (docs/cdda-disc-check-a1-spec.md, 3): build entries.c against this repository's production exit
# discovery in K-UI's "late" state, run it on each program READY on round 3's CD music route (zero-tail rows at
# their reviewed prefix), and compare with the diagnosis's static count. Programs are read in place.
# usage: B2_CORPUS=<corpus> reach.sh OUTDIR
set -eu
H=$(cd "$(dirname "$0")" && pwd); R=$(git -C "$H" rev-parse --show-toplevel); O=$(readlink -f "${1:?}")
: "${B2_CORPUS:?set B2_CORPUS}"
P=/dev/shm; d=$(mktemp -d "$P/a1reach.XXXXXX"); d=${d##*/}
trap 'rm -rf "${P:?}/${d:?}"' EXIT
T=$P/$d
F="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1
 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1
 -DKUI_NATIVE_PD107_RAM_END=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_EARLY_P2_FORM2=1
 -DKUI_NATIVE_LATE_ROUTE=1"
cc -std=c11 -O2 -Wall -Wextra -Werror -I"$R/include" -I"$R/src/loader" $F "$H/entries.c" \
  "$R/src/core/vmu_native_program.c" "$R/src/core/vmu_native_heap.c" "$R/src/core/vmu_native_exit.c" \
  "$R/src/core/vmu_native_patch.c" "$R/src/core/data.c" "$R/src/core/hash.c" -o "$T/entries"
python3 -I "$H/reach.py" "$T/entries" "$B2_CORPUS" \
  "$R/docs/evidence/cdda-f1-later-round-3/outputs/check4-route-E-new-new.jsonl" \
  "$R/docs/evidence/cdda-f1-later-round-3/console-2026-12-14/diagnosis/outputs/fn2-reach.jsonl" \
  "$O/reach.jsonl" > "$O/reach.txt"
cat "$O/reach.txt"
