#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Makes every file of outputs/ again, in order (ten minutes). One step can be run alone: its commands are below.
# usage: run.sh REPO CORPUS SCRATCH STANDARD_BUILD DIRECT_BUILD [OUT]
#   REPO            this repository with .deps and commit 8f2bfe5d; nothing in it changes
#   CORPUS          the folder that holds library.json and games/, read in place
#   SCRATCH         an empty folder outside the repository (about 300 MB; it will hold launch records and object files)
#   STANDARD_BUILD  a finished build folder of the everyday reader (../cdda-run-fix/build.sh standard DIR)
#   DIRECT_BUILD    a finished build folder of a reader made with TOY_HEAP_DIRECT=1 (see restart_callers.py)
#   OUT             where the outputs go; default: outputs/ beside this script
set -euo pipefail
R=${1:?usage: run.sh REPO CORPUS SCRATCH STANDARD_BUILD DIRECT_BUILD [OUT]}; C=$(readlink -f "${2:?}"); mkdir -p "${3:?}"
S=$(readlink -f "$3"); SB=${4:?}; DB=$(readlink -f "${5:?}"); H=$(cd "$(dirname "$0")" && pwd); V=$(cd "$H/.." && pwd)
O=${6:-$H/outputs}; mkdir -p "$O" "$S/wire"; O=$(readlink -f "$O"); export B2_CORPUS=$C PYTHONDONTWRITEBYTECODE=1
P=$(ls -d "$C"/games/714-*)/1ST_READ.BIN; Q=$(ls -d "$C"/games/1108-*)/1ST_READ.BIN; L=$(ls -d "$C"/games/715-*)/1ST_READ.BIN
bash "$H/trees.sh" "$R" "$S"; bash "$H/build.sh" "$S"
# 1. the programs
python3 -I "$H/facts.py" "$S/base" "$C" > "$O/facts.txt"
# 2. all 426: which start-up wrapper each names, and K-UI's controller proof with and without the two rows
B2_CORPUS=$C python3 -c 'import sys;sys.path.insert(0,sys.argv[1]);import corpus
for c in corpus.load().values(): print(c["id"].split("-")[0]+"\t"+c["path"])' "$V/cdda-b2-study-2026-12-05" > "$S/all.tsv"
"$S/h/layout_steps" < "$S/all.tsv" > "$S/steps.txt"
"$S/h/records" 37ff < "$S/all.tsv" > "$S/records.all" || true   # answers 1: many programs have no record
[ "$(grep -c ' whole file ' "$S/records.all")" = "$(wc -l < "$S/all.tsv")" ]
python3 -I "$H/counts.py" "$S/base" "$S/all.tsv" "$S/steps.txt" "$S/records.all" > "$O/counts.txt"
{ echo "== Why K-UI refuses the two today (../cdda-b2-seven-games-study/layout_steps.c; the line numbers are vmu_native_layout.c's)"
  python3 -I -c 'import re,sys
t=open(sys.argv[1]).read()
for i in ("714","1108"): print(re.search(r"^"+i+r": .*?(?=^\d+: |\Z)",t,re.M|re.S).group(0).rstrip())' "$S/steps.txt"
  for b in 37ff 7ff; do
    "$S/h/admit" $b brief < "$S/all.tsv" > "$S/a.$b"; "$S/h/admit_rows" $b brief < "$S/all.tsv" > "$S/b.$b"
    echo "== Controller proof over $(wc -l < "$S/a.$b") programs, rule bits $b: $(grep -c layout=yes "$S/a.$b") with a layout today, $(grep -c layout=yes "$S/b.$b") with the two rows. Every line that differs:"
    diff "$S/a.$b" "$S/b.$b" | grep '^[<>]' || true
  done; } > "$O/admission.txt"
# 3. the whole launch record, and the same record read back with K-UI's code as it is today
for i in 714 1108 715 1107; do printf '%s\t%s\n' $i "$(ls -d "$C"/games/$i-*)/1ST_READ.BIN"; done > "$S/four.tsv"
{ WIRE_OUT="$S/wire" "$S/h/records" 37ff < "$S/four.tsv"; echo "== Read back with K-UI's code as it is today:"; WIRE_IN="$S/wire" "$S/h/replay" 37ff < "$S/four.tsv"; } > "$O/records.txt"
# 4. each game's own start-up beside the reader's memory, and the reader's live check after it
bash "$H/model.sh" "$C" "$S" > "$O/model.txt"
python3 -I "$H/movie_work.py" "$S/base" "$C" > "$O/movie_work.txt"
# 5. how the programs use the lock that Seventh Cross's row is about
{ python3 -I "$H/lock_uses.py" "$P" 8c0d45e4; python3 -I "$H/lock_uses.py" "$Q" 8c14d75c; python3 -I "$H/lock_uses.py" "$L" 8c158278; } > "$O/lock_uses.txt"
# 6. what Marionette Handler's set-up and tear-down of each mode reach
{ echo "== the set-up of each mode"; python3 -I "$H/reach.py" "$P" 8C018A90; echo "== the tear-down of each mode"; python3 -I "$H/reach.py" "$P" 8C018C5C
  echo "== the second-start routine"; python3 -I "$H/reach.py" "$P" 8C018CB0; } > "$O/reach.txt"
# 7. the reader's row for Seventh Cross through the reader's own headers
bash "$H/fit_row.sh" "$S/base" "$C" "$S" > "$O/fit_row.txt"
# 8. Marionette Handler's second pool starts through the reader's own code
( cd "$S"; python3 -I "$H/restart_callers.py" rows "$DB" "$P" ) 2>&1 | sed -E 's/ in [0-9.]+s$//' > "$O/restart_callers.txt"
# 9. what the two switches change in a reader
bash "$H/reader_objects.sh" "$S" "$SB" > "$O/reader_objects.txt"
# 10. K-UI's real launch answer for all 426 with the everyday reader file, before and after
M=$V/cdda-run-fix/retail-native-cdda-1897440c59f4.kui
for t in base rows; do ( set +u; cd "$S/$t"; source .deps/kos/environ.sh > /dev/null 2>&1 || true
  make -n -B -f Makefile.dc BUILD_ID=000000000000 $(sed -n 's/^SRC="\([^"]*\)"$/\1/p' "$V/kui-launch-prep-speed/kspeed_route.sh" | tr ' ' '\n' | sed 's#^\(.*\)\.c$#build/dc/\1.o#') \
    build/dc/src/core/native_scan_index.o build/dc/src/core/hash.o build/dc/src/core/data.o build/dc/src/apps/games_retail.o ) > "$S/$t.lines" 2> /dev/null; done
touch "$S/base.jsonl" "$S/rows.jsonl" "$S/noflag.jsonl"
bash "$H/routes_rows.sh" "$S/base" "$S/base.lines" "$M" "$S/base.jsonl"
ROWS_ROUTE=1 bash "$H/routes_rows.sh" "$S/rows" "$S/rows.lines" "$M" "$S/rows.jsonl"
bash "$H/routes_rows.sh" "$S/rows" "$S/rows.lines" "$M" "$S/noflag.jsonl"
{ echo "== today, then with the two rows and the new reader's route"; python3 -I "$H/routes_differ.py" "$S/base.jsonl" "$S/rows.jsonl"
  echo "== today, then with the two rows but any other reader"; python3 -I "$H/routes_differ.py" "$S/base.jsonl" "$S/noflag.jsonl"; } > "$O/routes.txt"
ls "$O"
