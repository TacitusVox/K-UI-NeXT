#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The reader's per-program tables on the four programs, with the proposed row of fit-row.patch.
# usage: fit_row.sh TREE CORPUS SCRATCH > outputs/fit_row.txt
#   TREE    a checkout at or after 8f2bfe5d, read only; the patch is applied to a copy of its headers in SCRATCH
#   CORPUS  the folder that holds games/
set -e
H=$(cd "$(dirname "$0")" && pwd); T=$(cd "${1:?usage: fit_row.sh TREE CORPUS SCRATCH}" && pwd); C=${2:?}; S=${3:?}
mkdir -p "$S/fit"; cp -r "$T/include" "$T/Makefile.vmu-native-toy-suite" "$S/fit/"
patch -s -p1 -d "$S/fit" < "$H/fit-row.patch"
cc -std=c11 -O1 -Wall -Wextra -DKUI_NATIVE_SEVENTH_CROSS_FIT=1 -I"$S/fit/include" "$H/fit_row.c" \
  "$T/src/core/hash.c" "$T/src/core/data.c" -lz -o "$S/fit/fit_row"
for id in 714 1108 715 1107; do
  P=$(ls -d "$C"/games/"$id"-*); "$S/fit/fit_row" "$P/1ST_READ.BIN" "$P/IP.BIN"
done
