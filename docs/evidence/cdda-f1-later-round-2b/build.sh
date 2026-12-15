#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 2b (docs/cdda-f1-later-round-2b-spec.md 0, 3.7): the reader builds of this round, by A1's
# recipe (docs/evidence/cdda-disc-check-a1/build.sh new: round 3's recipe with TOY_DISC_CHECK_PASS=1). Run in a
# clean worktree (REPO).
#   new LABEL:  TOY_HEAP_DIRECT=1 as well, label the source commit (the round's reader)
#   off:        without TOY_HEAP_DIRECT, label 75805fbde542 (checks 1 and 2: must equal A1's b284a4a3...443dd)
# usage: REPO=... build.sh new LABEL | off
R=${REPO:?set REPO to a clean worktree}
P=$R/docs/evidence/cdda-stream-ports-round-1/build.sh
F="TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1"
case $1 in
  new) REPO=$R bash $P build/r2b-new ${2:?label} $F TOY_HEAP_DIRECT=1 ;;
  off) REPO=$R bash $P build/r2b-off 75805fbde542 $F ;;
  *) echo "unknown build $1" >&2; exit 2 ;;
esac || exit 1
cd "$R" && sha256sum $(ls build/r2b-new/retail-toy-test-105.kui build/r2b-off/retail-toy-test-105.kui 2>/dev/null)
