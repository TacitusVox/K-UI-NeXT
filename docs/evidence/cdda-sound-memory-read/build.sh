#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The sound-memory read (docs/cdda-sound-memory-read-spec.md 4.5, 7): the reader builds of this round, by round 2b's
# recipe (docs/evidence/cdda-f1-later-round-2b/build.sh new: fix A1's flags plus TOY_HEAP_DIRECT=1). Run in a clean
# worktree (REPO).
#   new LABEL:  TOY_GD_SOUND_READ=1 as well, label the source commit (the round's reader)
#   off LABEL:  round 2b's recipe without TOY_GD_SOUND_READ, label 9d30e9155a1e (check 1: must equal ed8915b1...d03c)
# usage: REPO=... build.sh new LABEL | off
R=${REPO:?set REPO to a clean worktree}
P=$R/docs/evidence/cdda-stream-ports-round-1/build.sh
F="TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1 TOY_HEAP_DIRECT=1"
case $1 in
  new) REPO=$R bash $P build/snd-new ${2:?label} $F TOY_GD_SOUND_READ=1 ;;
  off) REPO=$R bash $P build/snd-off 9d30e9155a1e $F ;;
  *) echo "unknown build $1" >&2; exit 2 ;;
esac || exit 1
cd "$R" && sha256sum $(ls build/snd-new/retail-toy-test-105.kui build/snd-off/retail-toy-test-105.kui 2>/dev/null)
