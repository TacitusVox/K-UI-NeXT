#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Fix A1 (docs/cdda-disc-check-a1-spec.md 3.7, 6): the reader builds of this round, by round 3's recipe
# (docs/evidence/cdda-f1-later-round-3/build.sh new: round 1b's recipe with TOY_LATE_ROUTE=1). Run in a clean
# worktree (REPO).
#   new LABEL:  TOY_DISC_CHECK_PASS=1 as well, label the source commit (the round's reader)
#   off:        without TOY_DISC_CHECK_PASS, label 40a75f064390 (check 1: must equal 9d66064f...316a)
# usage: REPO=... build.sh new LABEL | off
R=${REPO:?set REPO to a clean worktree}
P=$R/docs/evidence/cdda-stream-ports-round-1/build.sh
F="TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1"
case $1 in
  new) REPO=$R bash $P build/a1-new ${2:?label} $F TOY_DISC_CHECK_PASS=1 ;;
  off) REPO=$R bash $P build/a1-off 40a75f064390 $F ;;
  *) echo "unknown build $1" >&2; exit 2 ;;
esac || exit 1
cd "$R" && sha256sum $(ls build/a1-new/retail-toy-test-105.kui build/a1-off/retail-toy-test-105.kui 2>/dev/null)
