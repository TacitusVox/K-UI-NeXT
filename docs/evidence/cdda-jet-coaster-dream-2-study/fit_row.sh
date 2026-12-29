#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The proposed row (fit-row.patch, not applied to the tree) through the reader's own headers.
# usage: fit_row.sh TREE CORPUS SCRATCH > fit_row.txt
#   TREE: a tree at or after 0849b06e (reader Y's switch); its two files are copied and patched in SCRATCH.
set -euo pipefail
T=$1 G=$2/games/607-T41201M-JETCOASTER-DREAM2 W=$3
H=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$W/fit/include/kui"
cp "$T/Makefile.vmu-native-toy-suite" "$W/fit/"
cp "$T/include/kui/game_memory_fit.h" "$T/include/kui/game_memory_fit_catalog.inc" "$W/fit/include/kui/"
patch -s -d "$W/fit" -p1 < "$H/fit-row.patch"
cc -std=c11 -O1 -Wall -Wextra -DKUI_NATIVE_COASTER2_FIT=1 -I"$W/fit/include" -I"$T/include" \
  "$H/fit_row.c" "$T/src/core/hash.c" "$T/src/core/data.c" -lz -o "$W/fit/fit_row"
"$W/fit/fit_row" "$G/1ST_READ.BIN" "$G/IP.BIN"
