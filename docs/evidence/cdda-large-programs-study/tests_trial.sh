#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The two repository tests that the new rows touch, first as they are, then with the proposed changes
# (make_trial_tests.py), on a copy of the tree that holds the proposed source edits and the new large rows; then with
# four mistakes put in, one at a time, which they must find. The programs are read in place. A minute. The copy is
# changed.
# usage: tests_trial.sh TREE CORPUS SCRATCH
set -euo pipefail
E=$(cd "$(dirname "$0")" && pwd); T=$(readlink -f "$1"); G=$(readlink -f "$2")/games; W=$(readlink -f "$3")/tests; mkdir -p "$W"
trap 'rm -rf "${W:?}"' EXIT
d() { ls -d "$G/$1"-*; }
boot() { local p; p=$(d "$1"); echo "$p/$(python3 -I -c 'import sys;print(open(sys.argv[1],"rb").read()[0x60:0x70].decode("latin1").strip())' "$p/IP.BIN")"; }
rows() { (cd "$T"; python3 tests/test_games_native_large_rows.py "$@" 2>&1; true) | sed "s#$G/##g"; }
# test_game_memory_fit.c takes the programs and their boot sectors in the catalog's order: Speed Devils (US, Europe,
# Japan), then the rows behind a switch.
fit() { # flags, programs
  local flags=$1 a=() n; shift
  for n in "$@"; do a+=("$(boot "$n")" "$(d "$n")/IP.BIN"); done
  cc -std=c11 -O1 -Wall -Wextra -Werror $flags -I"$T/include" "$T/src/core/hash.c" "$T/src/core/data.c" \
     "$T/tests/test_game_memory_fit.c" -o "$W/fit"
  (ulimit -c 0; "$W/fit" "${a[@]}" 2>&1; true) 2>/dev/null | sed "s#$G/##g; s#^fit: .*/tests/\([a-z_]*\.c\):[0-9]*: #stops in tests/\1, #"
}
ON=-DKUI_NATIVE_LARGE_FIT=1; SPEED="1220 1218 1219"
echo "== as they are today, on the changed source"
echo "large rows: $(rows | tail -1)"
echo "memory rows, the new switch on: $(fit $ON | tail -1)"
python3 -I "$E/make_trial_tests.py" "$T" > /dev/null
echo "== with the proposed changes"
rows $(for i in 1230 1231 891 581 582 662 1098; do boot $i; done)
echo "-- memory rows, the new switch off"; fit "" $SPEED
echo "-- memory rows, the new switch on"; fit $ON $SPEED 1098
echo "== with a mistake put in: each must stop a test"
bad() { # what, file, old, new, then the check
  local what=$1 file=$T/$2 old=$3 new=$4 last; shift 4
  cp "$file" "$W/keep"; python3 -I -c 'import sys
p,a,b=sys.argv[1:];s=open(p).read();assert s.count(a)==1,(s.count(a),a);open(p,"w").write(s.replace(a,b))' "$file" "$old" "$new"
  last=$("$@" | tail -1); cp "$W/keep" "$file"; echo "$what: $last"
  case "$last" in *CalledProcessError*|*error:*) echo "that is a compile error, not a finding"; exit 1;; esac
}
C=src/apps/games_native_cache.inc; M=include/kui/game_memory_fit_catalog.inc
bad "L.O.L.'s row open to a reader without exit rules" $C '==NATIVE_LARGE_RULES?rules:' '==NATIVE_LARGE_RULES?(rules || dual):' rows
bad "Incoming's rows open to the everyday reader" $C '?m:tail))return row;' '?m:(tail || rules)))return row;' rows
bad "a wrong heap start-up address in Incoming (E)'s direct-tail row" include/kui/native_direct_tail.h \
  '{11448614u,0x8c096da0u,' '{11448614u,0x8c096da4u,' rows
bad "one halfword of Expendable (J)'s row left out" $M $'    {0x004266, 0x0089, 0x0084},\n' '' fit $ON $SPEED 1098
