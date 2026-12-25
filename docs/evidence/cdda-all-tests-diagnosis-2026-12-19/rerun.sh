#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Reruns this folder's host results. Nothing here is built, and nothing was
# run on a console.
# usage, from the repository root:
#   B2_CORPUS=BUNDLE LT=FOLDER bash docs/evidence/cdda-all-tests-diagnosis-2026-12-19/rerun.sh OUT
# BUNDLE: the owner's corpus bundle (games/<id>/1ST_READ.BIN and
# startup-info.json), read in place. FOLDER: the folder that holds Looney
# Tunes Space Race's SPACERACE.BIN, read in place. OUT: a new folder.
# Every script runs under python3 -I -B and prints addresses, values,
# counts and short mnemonics only.
set -e
R=$(git rev-parse --show-toplevel); H=$R/docs/evidence/cdda-all-tests-diagnosis-2026-12-19
C=${B2_CORPUS:?}; L=${LT:?}; mkdir -p "$1"; OUT=$(readlink -f "$1")
T=$R/docs/evidence/cdda-all-tests-19dec/console-2026-12-19
python3 -I -B "$H/lt_first_request.py" "$L" > "$OUT/lt-first-request.txt"
python3 -I -B "$H/sg2_boot_compare.py" "$C" > "$OUT/sg2-boot-compare.txt"
python3 -I -B "$H/console_records.py" "$T/launch-timing.txt" > "$OUT/console-records.txt"
python3 -I -B "$R/tools/toy_cdda_report.py" "$T/STREAM.TXT" |
  awk '/SLOT 004/{exit} {print}' > "$OUT/stream-slots-000-003.txt"
diff -r "$H/outputs" "$OUT" && echo "same as outputs/"
