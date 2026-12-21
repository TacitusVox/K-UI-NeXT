#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Every deliberate fault from mutate.py must make run.sh fail, and fail in a
# check (a transcript difference, a failed SCI3-only check or a model
# assertion), not in the compiler. Prototype evidence, not repository code.
#
#   mutants.sh <repository> <sketch.c> <work directory> [jobs]
set -eu
REPO=$1; SKETCH=$2; WORK=$3; JOBS=${4:-4}
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$WORK"
python3 "$HERE/mutate.py" "$SKETCH" "$WORK/src" > "$WORK/list.txt"
one() { # name: run.sh on one faulted copy; its verdict into <name>.result
    name=$1
    if sh "$HERE/run.sh" "$REPO" "$WORK/src/$name.c" "$WORK/$name" > "$WORK/$name.log" 2>&1; then
        echo "MISSED" > "$WORK/$name.result"
    elif grep -q 'error:' "$WORK/$name.log" && ! grep -q '^DIFF\|^FAIL\|^STOP' "$WORK/$name.log"; then
        echo "UNBUILT $(grep -m 1 'error:' "$WORK/$name.log" | cut -c1-150)" > "$WORK/$name.result"
    else
        echo "caught  $(grep -c '^DIFF' "$WORK/$name.log") transcripts differ, $(grep -c '^STOP' "$WORK/$name.log") runs stopped by the model, $(grep -c '^FAIL  ' "$WORK/$name.log") builds fail their own checks" > "$WORK/$name.result"
    fi
    rm -rf "${WORK:?}/$name"
}
running=0
while IFS="$(printf '\t')" read -r name what; do
    one "$name" &
    running=$((running + 1))
    if [ "$running" -ge "$JOBS" ]; then wait; running=0; fi
done < "$WORK/list.txt"
wait
missed=0; total=0
while IFS="$(printf '\t')" read -r name what; do
    total=$((total + 1))
    verdict=$(cat "$WORK/$name.result")
    case $verdict in
    caught*) printf 'caught  %-26s %s\n        %s\n' "$name" "$what" "${verdict#caught  }" ;;
    *) printf '%-7s %-26s %s\n' "${verdict%% *}" "$name" "$what"; missed=$((missed + 1)) ;;
    esac
done < "$WORK/list.txt"
echo "$((total - missed)) of $total deliberate faults caught by a check"
[ "$missed" -eq 0 ]
