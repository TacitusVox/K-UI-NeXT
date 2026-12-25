#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The two memory-fit rows through the reader's own header (fit_rows.py, fit_row.c), and the catalog's
# other rows unchanged without the switch.
# usage: fit.sh CORPUS SCRATCH > outputs/fit.txt      (the corpus is read in place; a second or two)
set -euo pipefail
C=$1; W=$2
H=$(cd "$(dirname "$0")" && pwd); T=$(cd "$H/../../.." && pwd)
mkdir -p "$W"
python3 -I "$H/fit_rows.py" "$T" "$W/proto"
cc -std=c11 -O1 -Wall -Wextra -DKUI_NATIVE_VRALLY=1 -I "$W/proto/include" -I "$T/include" "$H/fit_row.c" -lz -o "$W/fit_row"
U="$C/games/1314-T15110N-TEST-DRIVE-V-RALLY"; V="$C/games/1393-T15105D-50-V-RALLY-2-EXPERT-EDITION"
"$W/fit_row" "T15110N" 05060CBC "$U/1ST_READ.BIN" "$U/IP.BIN" "$V/IP.BIN"
"$W/fit_row" "T15105D 50" 2E87C2B4 "$V/1ST_READ.BIN" "$V/IP.BIN" "$U/IP.BIN"
printf '#include "kui/game_memory_fit.h"\nunsigned long rows(void){return KUI_GAME_MEMORY_FIT_COUNT;}\n' > "$W/count.c"
for sw in "" "-DKUI_NATIVE_VRALLY=0"; do
    cc -std=c11 -O1 $sw -I "$W/proto/include" -I "$T/include" -c "$W/count.c" -o "$W/new.o"
    cc -std=c11 -O1 $sw -I "$T/include" -c "$W/count.c" -o "$W/old.o"
    cmp "$W/new.o" "$W/old.o" && echo "without the switch${sw:+ ($sw)}: the catalog compiles to the same object as today's"
done
