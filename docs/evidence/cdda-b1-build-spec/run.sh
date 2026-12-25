#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Reruns this folder's checks into outputs/. The programs stay where they are.
# usage: B2_CORPUS=<the corpus folder> run.sh WORK_DIR   (a scratch folder outside the tree; the tree needs .deps)
set -e
: "${B2_CORPUS:?set B2_CORPUS to the corpus folder}"
H=$(cd "$(dirname "$0")" && pwd);R=$(git -C "$H" rev-parse --show-toplevel);W=$(mkdir -p "${1:?usage: run.sh WORK_DIR}" && readlink -f "$1")
O=$H/outputs;mkdir -p "$O";cd "$R"
python3 -I "$H/programs.py" facts > "$O/programs.txt"
python3 -I "$H/rows.py" "$R/docs/evidence/cdda-b2-study-2026-12-05" > "$W/b1_rows.h" 2>/dev/null
bash "$H/build.sh" "$R" "$W/bin" "$W/b1_rows.h"
python3 -I "$H/programs.py" paths | "$W/bin/b1_records" 7ff > "$O/records.txt"
source .deps/kos/environ.sh >/dev/null 2>&1;export PATH=$R/.deps/sh-elf/bin:$PATH
make -n -B -f Makefile.vmu-native-toy-suite-sci3-test $(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt) \
  TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 \
  TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 \
  TOY_ROUTE_REBIND=1 TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1 $(cat docs/evidence/cdda-run-fix/recipes/standard) \
  BUILD_ID=000000000000 BUILD="$W/n" KUI_SCI3=1 KUI_CDDA_RUN=1 "$W/n/retail-toy-test-105.kui" > "$W/make-n.txt" 2>&1
python3 -I "$H/stage_switches.py" "$W/make-n.txt" > "$O/stage-switches.txt"
{ for x in "1147 8C09EC70" "1322 8C09F190" "1324 8C09F130" "1358 8C10320C" "1359 8C0F852C" "449 8C15D2C8";do
    python3 -I "$H/programs.py" callers $x;done; } > "$O/hook-callers.txt"
