#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1b (docs/cdda-f1-later-round-1b-spec.md 3.5): the reader builds of this round, by round 2's
# recipe (F-1 later kinds round 1's, pd 1.07 round 3's with TOY_ZERO_TAIL=1, and TOY_HEAP_CALL=1). Run in a clean
# worktree (REPO).
#   new LABEL:  TOY_EARLY_P2_FORM2=1 as well, label the reader's side (the round's reader)
#   off:        without TOY_EARLY_P2_FORM2, label 76ed0379abc9 (check 2: must equal 931b2753...)
#   base:       round 2's recipe, label 76ed0379abc9 (check 1, in the base's worktree)
# usage: REPO=... build.sh new LABEL | off | base
R=${REPO:?set REPO to a clean worktree}
P=$R/docs/evidence/cdda-stream-ports-round-1/build.sh
F="TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1"
case $1 in
  new) REPO=$R bash $P build/f2-new ${2:?label} $F TOY_EARLY_P2_FORM2=1 ;;
  off) REPO=$R bash $P build/f2-off 76ed0379abc9 $F ;;
  base) REPO=$R bash $P build/f2-base 76ed0379abc9 $F ;;
  *) echo "unknown build $1" >&2; exit 2 ;;
esac || exit 1
cd "$R" && sha256sum $(ls build/f2-new/retail-toy-test-105.kui build/f2-off/retail-toy-test-105.kui build/f2-base/retail-toy-test-105.kui 2>/dev/null)
