#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Reruns this folder's host results. Nothing here is built, and nothing was
# run on a console.
# usage, from the repository root:
#   B2_CORPUS=BUNDLE bash docs/evidence/cdda-sg2-capcom-freeze-2026-12-19/rerun.sh OUT
# BUNDLE: the owner's 20 November corpus bundle (games/<row>/1ST_READ.BIN,
# IP.BIN, disc.gdi and startup-info.json for rows 1230, 1231 and 677), read
# in place. OUT: a new folder. Every script runs under python3 -I -B and
# prints addresses, values, counts, hashes and short mnemonics only.
set -e
R=$(git rev-parse --show-toplevel); H=$R/docs/evidence/cdda-sg2-capcom-freeze-2026-12-19
C=${B2_CORPUS:?}; mkdir -p "$1"; OUT=$(readlink -f "$1")
python3 -I -B "$H/sg2_program.py" "$C" > "$OUT/program.txt"
python3 -I -B "$H/sg2_chains.py" "$C" > "$OUT/chains.txt"
python3 -I -B "$H/sg2_known_dumps.py" "$C" "$R" > "$OUT/known-dumps.txt"
diff -r "$H/outputs" "$OUT" && echo "same as outputs/"
