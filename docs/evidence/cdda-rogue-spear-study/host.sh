#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# K-UI's own launch proof on RELEASE.BIN, with the page's place for the reader as a trial row. Uses the harness of the seven
# games study, copied to SCRATCH; nothing is written elsewhere. usage: host.sh TREE RELEASE.BIN SCRATCH
set -e
T=$(readlink -f "$1");P=$(readlink -f "$2");O=$(mkdir -p "$3" && readlink -f "$3");E=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$O/h" "$O/wire";cp "$T"/docs/evidence/cdda-b2-seven-games-study/*.{c,py,sh} "$O/h/";cp "$E/rows.py" "$E/exits_show.c" "$O/h/"
printf 'RSGAME\t%s\n' "$P" > "$O/paths.tsv"
bash "$O/h/build.sh" "$T" "$O/b" "$O/paths.tsv"
sw=$(grep -E " -c src/core/vmu_native_exit\.c " "$O/b/lines.txt" | head -1 | tr ' ' '\n' | grep -E '^-DKUI_' | grep -v KUI_BUILD_ID | tr '\n' ' ')
( cd "$T";cc -std=c11 -O1 -w $sw -I include -I src/core "$O/h/exits_show.c" "$O"/b/vmu_native_*.o \
  "$O"/b/{hash,data,native_scan_index,native_sdk_sci_family}.o -o "$O/b/exits_show" )
cd "$O"
for r in 37ff 7ff;do echo "== the launch record with the trial row, exit rules $r: made, then replayed with K-UI's own layout and exit code"
  WIRE_OUT=wire b/records $r < paths.tsv;WIRE_IN=wire b/replay $r < paths.tsv;done
echo "== the exit proof, step by step";b/exit_steps 37ff < paths.tsv
echo "== the layout proof, step by step";b/layout_steps 37ff < paths.tsv
echo "== the exits";b/exits_show 37ff "$P" 8C2F4278
