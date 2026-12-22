#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Every deliberate fault of tests/sci3_cdda_faults.py (the CD music form,
# docs/cdda-sci3-port-spec.md 6.4) must make tests/run_sci3_cdda.sh fail,
# and fail in a check (a transcript difference, a failed SCI3 check or a
# model stop), not in the compiler.
#
#   tests/run_sci3_cdda_faults.sh [work directory] [jobs]
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/.." && pwd)
WORK=${1:-$REPO/build/sci3-cdda-faults}; JOBS=${2:-4}
SCI3=$REPO/src/experimental/sci3/sci3.c
mkdir -p "$WORK"
WORK=$(cd "$WORK" && pwd)
python3 "$HERE/sci3_cdda_faults.py" "$SCI3" "$WORK/src" > "$WORK/list.txt"
one() { # name: run_sci3.sh on one faulted copy; its verdict into <name>.result
    name=$1
    if sh "$HERE/run_sci3_cdda.sh" "$WORK/$name" "$WORK/src/$name.c" > "$WORK/$name.log" 2>&1; then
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
    caught*) printf 'caught  %-28s %s\n        %s\n' "$name" "$what" "${verdict#caught  }" ;;
    *) printf '%-7s %-28s %s\n' "${verdict%% *}" "$name" "$what"; missed=$((missed + 1)) ;;
    esac
done < "$WORK/list.txt"
echo "$((total - missed)) of $total deliberate faults caught by a check"
[ "$missed" -eq 0 ]
