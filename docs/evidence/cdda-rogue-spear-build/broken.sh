#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Check 7 (docs/cdda-rogue-spear-study.md 6.5): reader r broken in one place at a time, then installer.py on it.
# Each must end as BROKEN or with the reader's own stop page. Run in a clean worktree with .deps; it is put back after.
# usage: broken.sh STATE RELEASE.BIN WORKDIR putback|check|write|second
#   putback  the stage never gives the borrowed call its address back
#   check    the worker still looks for the hook in the literal
#   write    the put-back's write does not reach memory
#   second   putback, and the game makes its call again
set -e
H=$(cd "$(dirname "$0")" && pwd); cd "$H"; cd "$(git rev-parse --show-toplevel)"
W=$3; STAGE=src/loader/vmu_native_passive_stage.inc; WORKER=src/loader/vmu_native_passive.c
git diff --quiet -- "$STAGE" "$WORKER"
trap 'git checkout -q -- "$STAGE" "$WORKER"' EXIT
K=$4; FLAGS=
case $K in
second) K=putback; FLAGS=--second-pass;;
write) FLAGS=--lose-write; K=whole;;
esac
if [ ! -f "$W/$K/stage.elf" ]; then
  case $K in
  putback) sed -i 's/^#if KUI_NATIVE_ROGUE_SPEAR$/#if 0/' "$STAGE"; ! git diff --quiet -- "$STAGE";;
  check) sed -i -e 's/^#if KUI_NATIVE_ROGUE_SPEAR$/#if 0/' -e 's/^#elif KUI_NATIVE_ROGUE_SPEAR$/#elif 0/' "$WORKER"
         ! git diff --quiet -- "$WORKER";;
  esac
  "$H/build.sh" r "$W/$K" 000000000000 >"$W/$K.log" 2>&1
fi
python3 -I "$H/installer.py" . "$W/$K" "$1" "$2" "$W/ram-$4.bin" $FLAGS || echo "(ends with $?)"
rm -f "$W/ram-$4.bin"
