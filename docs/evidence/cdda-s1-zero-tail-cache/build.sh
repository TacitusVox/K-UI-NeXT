#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Fix S1 (docs/cdda-s1-zero-tail-cache-spec.md 3.4, 7): the reader builds of this round, by fix A1's recipe
# (docs/evidence/cdda-disc-check-a1/build.sh new: round 3's recipe with TOY_DISC_CHECK_PASS=1). Run in a clean
# worktree (REPO).
#   new LABEL:  TOY_ZERO_TAIL_CACHED=1 as well, label the source commit (the round's reader)
#   off:        A1's recipe without TOY_ZERO_TAIL_CACHED, label 75805fbde542 (check 1: must equal b284a4a3...361443dd)
# usage: REPO=... build.sh new LABEL | off
R=${REPO:?set REPO to a clean worktree}
P=$R/docs/evidence/cdda-stream-ports-round-1/build.sh
F="TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1"
case $1 in
  new) REPO=$R bash $P build/s1-new ${2:?label} $F TOY_ZERO_TAIL_CACHED=1 ;;
  off) REPO=$R bash $P build/s1-off 75805fbde542 $F ;;
  *) echo "unknown build $1" >&2; exit 2 ;;
esac || exit 1
cd "$R" && sha256sum $(ls build/s1-new/retail-toy-test-105.kui build/s1-off/retail-toy-test-105.kui 2>/dev/null)
