#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 2 (docs/cdda-f1-later-round-2-spec.md 3.7): the reader builds of this round, by F-1 later
# kinds round 1's recipe (pd 1.07 round 3's with TOY_ZERO_TAIL=1). Run in a clean worktree (REPO).
#   new LABEL: TOY_HEAP_CALL=1 as well, label the reader's side (the round's reader)
#   off:       without TOY_HEAP_CALL, label 005d600b1889 (check 2: must equal d48d8fda...)
# usage: REPO=... build.sh new LABEL | off
R=${REPO:?set REPO to a clean worktree}
P=/home/user/K-UI-NeXT/docs/evidence/cdda-stream-ports-round-1/build.sh
case $1 in
  new) REPO=$R bash $P build/hc-new ${2:?label} TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 ;;
  off) REPO=$R bash $P build/hc-off 005d600b1889 TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 ;;
  *) echo "unknown build $1" >&2; exit 2 ;;
esac || exit 1
cd "$R" && sha256sum $(ls build/hc-new/retail-toy-test-105.kui build/hc-off/retail-toy-test-105.kui 2>/dev/null)
