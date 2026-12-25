#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Reruns this folder's host results. Nothing here is built, and nothing was
# run on a console.
# usage, from the repository root:
#   B2_CORPUS=BUNDLE bash docs/evidence/cdda-plasma-sword-e-read-2026-12-19/rerun.sh OUT
# BUNDLE: the owner's corpus bundle (games/<id>/1ST_READ.BIN), read in place.
# OUT: a new folder for the results; compare it with this folder's outputs/.
# Every script runs under python3 -I -B (no bytecode written) and prints
# addresses, sizes, counts and yes/no only.
set -e
R=$(git rev-parse --show-toplevel); H=$R/docs/evidence/cdda-plasma-sword-e-read-2026-12-19
C=${B2_CORPUS:?}; mkdir -p "$1"; OUT=$(readlink -f "$1")
P=$C/games/890-T7005D-50-PLASMA-SWORD/1ST_READ.BIN
python3 -I -B "$H/between.py" "$P" 8 > "$OUT/between-depth8.txt"
python3 -I -B "$H/between.py" "$P" 16 > "$OUT/between-depth16.txt"
python3 -I -B "$H/row.py" "$P" > "$OUT/row.txt"
python3 -I -B "$H/others.py" "$P" > "$OUT/others.txt"
for f in between-depth8 between-depth16 row others; do
  cmp "$OUT/$f.txt" "$H/outputs/$f.txt" && echo "$f: same"
done
