#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# ggs: the reader for the sample disc of Guilty Gear X (Japan) (../../cdda-unknown-sound-driver-study.md 6): the standard reader with SCI3 and runs,
# round B1's table, a bad block read again at once, and TOY_GGX=2 with its sound
# driver and its request. The recipe of ../cdda-ggs-guard-build with TOY_WIRE_TIMER_ZERO=1: a spare timer whose table entry is zero may be taken.
# usage: build.sh NAME BUILD_DIR [LABEL]
#   LABEL defaults to the commit that added recipes/NAME (the reader's build ID).
#   REPO (default: this repository) is the tree to build in, a clean worktree with .deps.
set -e
H=$(cd "$(dirname "$0")" && pwd)
N=${1:?usage: build.sh NAME BUILD_DIR [LABEL]}; B=${2:?usage: build.sh NAME BUILD_DIR [LABEL]}
R=${REPO:-$(git -C "$H" rev-parse --show-toplevel)}
L=${3:-$(git -C "$H" log --diff-filter=A --format=%H -- "$H/recipes/$N" | cut -c1-12)}
cd "$R"
source .deps/kos/environ.sh >/dev/null 2>&1 || true
export PATH=$R/.deps/sh-elf/bin:$PATH PYTHONDONTWRITEBYTECODE=1
make -j4 -f Makefile.vmu-native-toy-suite-sci3-test \
  $(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt) \
  TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 \
  TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 \
  TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 \
  TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1 $(cat "$H/recipes/$N") \
  BUILD_ID="$L" BUILD="$B" KUI_SCI3=1 KUI_CDDA_RUN=1 "$B/retail-toy-test-105.kui"
