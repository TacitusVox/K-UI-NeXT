#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# handoff.c on Expendable (J): the stage's hand-over as it is today and as proposed, with the proposed row in both.
# usage: B2_CORPUS=... handoff.sh TREE     TREE: the trial tree (make_trial_tree.py)
set -e
H=$(cd "$(dirname "$0")" && pwd); T=$(readlink -f "$1"); R=${REPO:-$(git -C "$H" rev-parse --show-toplevel)}
W=$(mktemp -d); trap 'rm -rf "${W:?}"' EXIT; D=$(ls -d "$B2_CORPUS"/games/1098-*)
cd "$T"
for v in today proposed; do
  [ $v = today ] && inc=$R/src/loader/native_game_vga_stage.inc || inc=$T/src/loader/native_game_vga_stage.inc
  cc -std=c11 -O1 -w -DSTAGE_INC="\"$inc\"" -DKUI_GAME_TV60=1 -DKUI_GAME_MEMORY_FIT=1 -DKUI_GAME_LOW_KEEP=1 \
    -DKUI_GAME_PORT_SPLIT=1 -DKUI_NATIVE_LARGE_FIT=1 -DKUI_GAME_MEMORY_FIT_OWN_SIZE=1 -I include -I src/loader "$H/handoff.c" src/core/hash.c src/core/data.c -o "$W/$v"
  echo "== the hand-over $v, the whole file"; "$W/$v" "$D/1ST_READ.BIN" "$D/IP.BIN" 0
  echo "== the hand-over $v, after the direct tail's cut"; "$W/$v" "$D/1ST_READ.BIN" "$D/IP.BIN" 6
done
