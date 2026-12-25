#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 3 (docs/cdda-f1-later-round-3-spec.md 0, 3.7): the reader builds of this round, by round 1b's
# recipe (round 2's with TOY_EARLY_P2_FORM2=1: docs/evidence/cdda-f1-later-round-1b/build.sh new). Run in a clean
# worktree (REPO).
#   new LABEL:  TOY_LATE_ROUTE=1 as well, label the reader's side (the round's reader)
#   off:        without TOY_LATE_ROUTE, label ccc4bb8af0f3 (check 2: must equal 815e1f0d...)
# usage: REPO=... build.sh new LABEL | off
R=${REPO:?set REPO to a clean worktree}
P=$R/docs/evidence/cdda-stream-ports-round-1/build.sh
F="TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1"
case $1 in
  new) REPO=$R bash $P build/f3-new ${2:?label} $F TOY_LATE_ROUTE=1 ;;
  off) REPO=$R bash $P build/f3-off ccc4bb8af0f3 $F ;;
  *) echo "unknown build $1" >&2; exit 2 ;;
esac || exit 1
cd "$R" && sha256sum $(ls build/f3-new/retail-toy-test-105.kui build/f3-off/retail-toy-test-105.kui 2>/dev/null)
