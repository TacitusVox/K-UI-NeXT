#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Trial reader S (docs/cdda-looney-tunes-l1-spec.md 3.4, commit 2): the standard
# CD music reader's recipe (the E1b line plus TOY_EXIT_J=1 TOY_R3_ROWS=1, through
# docs/evidence/cdda-stream-ports-round-1/build.sh, which builds 78b9fec622e6)
# with TOY_SPACE_RACE_FIT=1 added. Nothing else.
# usage: build_s.sh BUILD_DIR [LABEL]
#   LABEL defaults to the first 12 hex digits of the tree's HEAD, which must be
#   the commit that added this file (S's build ID).
# REPO (default /home/user/K-UI-NeXT) is the tree to build in, a clean worktree.
R=${REPO:-/home/user/K-UI-NeXT}
B=${1:?usage: build_s.sh BUILD_DIR [LABEL]}
L=${2:-$(git -C "$R" rev-parse --short=12 HEAD)}
E1B="TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 \
TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1 \
TOY_ZERO_TAIL_CACHED=1 TOY_ROUTE_BIND_CACHED=1 TOY_EARLY_P2_FORM3=1"
REPO=$R exec bash "$R/docs/evidence/cdda-stream-ports-round-1/build.sh" "$B" "$L" \
  $E1B TOY_EXIT_J=1 TOY_R3_ROWS=1 TOY_SPACE_RACE_FIT=1
