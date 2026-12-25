#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1 (docs/cdda-f1-later-round-1-spec.md): the reader builds of this round, by pd 1.07 round
# 3's recipe (the stream-ports recipe with TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1
# TOY_PD107_RAM_END=1). Run in a clean worktree (REPO).
#   new LABEL: TOY_ZERO_TAIL=1 as well, label the reader's side (the round's reader)
#   off:       without TOY_ZERO_TAIL, label 36dda6dc085a (check 2: must equal 9aab6ad6...)
# usage: REPO=... build.sh new LABEL | off
R=${REPO:?set REPO to a clean worktree}
P=/home/user/K-UI-NeXT/docs/evidence/cdda-stream-ports-round-1/build.sh
case $1 in
  new) REPO=$R bash $P build/zt-new ${2:?label} TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 ;;
  off) REPO=$R bash $P build/zt-off 36dda6dc085a TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 ;;
  *) echo "unknown build $1" >&2; exit 2 ;;
esac || exit 1
cd "$R" && sha256sum $(ls build/zt-new/retail-toy-test-105.kui build/zt-off/retail-toy-test-105.kui 2>/dev/null)
