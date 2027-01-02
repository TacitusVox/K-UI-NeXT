#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Quake III's memory-fit row through the reader's own header (fit_rows.py, fit_row.c), and the
# catalog's other rows unchanged without the switch.
# usage: fit.sh FILES SCRATCH > outputs/fit.txt      (the owner's files are read in place; a second or two)
set -euo pipefail
F=$1; W=$2
H=$(cd "$(dirname "$0")" && pwd); T=$(cd "$H/../../.." && pwd)
mkdir -p "$W"
python3 -I "$H/fit_rows.py" "$T" "$W/proto"
cc -std=c11 -O1 -Wall -Wextra -DKUI_NATIVE_QUAKE3=1 -I "$W/proto/include" -I "$T/include" "$H/fit_row.c" -lz -o "$W/fit_row"
"$W/fit_row" "MK-51061" 0FA92117 "$F/QUAKE3/Q3_USA.BIN" "$F/IP.BIN"
printf '#include "kui/game_memory_fit.h"\nunsigned long rows(void){return KUI_GAME_MEMORY_FIT_COUNT;}\n' > "$W/count.c"
for sw in "" "-DKUI_NATIVE_QUAKE3=0"; do
    cc -std=c11 -O1 $sw -I "$W/proto/include" -I "$T/include" -c "$W/count.c" -o "$W/new.o"
    cc -std=c11 -O1 $sw -I "$T/include" -c "$W/count.c" -o "$W/old.o"
    cmp "$W/new.o" "$W/old.o" && echo "without the switch${sw:+ ($sw)}: the catalog compiles to the same object as today's"
done
