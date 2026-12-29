#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# K-UI's launch check (../cdda-large-programs-study/route.sh) on the nine discs, on L.O.L. and Jet Coaster Dream, and on
# Expendable (US, E) and Incoming (J) beside them: with the reader "rows" and with the everyday reader, each program held
# whole and with room for 5,000,000 bytes (a larger one is then read in pieces).
# usage, from the tree: B2_CORPUS=<bundle> launch_check.sh MAKELOG ROWS.kui SCRATCH
#   MAKELOG: make -n -B -f Makefile.dc BUILD_ID=000000000000 build/dc/src/apps/games_retail.o build/dc/src/core/*.o (names)
set -eo pipefail
ML=$(readlink -f "$1"); M=$(readlink -f "$2"); S=$(mkdir -p "$3" && readlink -f "$3"); V=docs/evidence/cdda-large-programs-study
for r in rows everyday; do [ $r = rows ] && k=$M || k=docs/evidence/cdda-run-fix/retail-native-cdda-1897440c59f4.kui
  for l in 0 5000000; do [ $l = 0 ] && { L=; w="held whole"; } || { L=$l; w="room for 5,000,000 bytes"; }
    BOOT_LIMIT=$L bash $V/route.sh . "$ML" "$k" "$S/r.jsonl" 607 464 1220 1218 1219 1252 581 582 1098 662 606 583 424 742 > "$S/r.log" 2>&1
    echo "== $r reader, $w"; python3 -I $V/route_table.py "$S/r.jsonl"
  done
done
