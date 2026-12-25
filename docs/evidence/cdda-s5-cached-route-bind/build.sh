#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Fix S5 (docs/cdda-s5-cached-route-bind-spec.md 3.4, 7): the reader builds of this round, by S1's recipe
# (docs/evidence/cdda-s1-zero-tail-cache/build.sh new: fix A1's flags plus TOY_ZERO_TAIL_CACHED=1). Run in a clean
# worktree (REPO).
#   new LABEL:  TOY_ROUTE_BIND_CACHED=1 as well, label the source commit (the round's reader)
#   off:        S1's recipe without TOY_ROUTE_BIND_CACHED, label 84b6a23bde6c (check 1: must equal cd62a170...affc)
# usage: REPO=... build.sh new LABEL | off
R=${REPO:?set REPO to a clean worktree}
P=$R/docs/evidence/cdda-stream-ports-round-1/build.sh
F="TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1 TOY_ZERO_TAIL_CACHED=1"
case $1 in
  new) REPO=$R bash $P build/s5-new ${2:?label} $F TOY_ROUTE_BIND_CACHED=1 ;;
  off) REPO=$R bash $P build/s5-off 84b6a23bde6c $F ;;
  *) echo "unknown build $1" >&2; exit 2 ;;
esac || exit 1
cd "$R" && sha256sum $(ls build/s5-new/retail-toy-test-105.kui build/s5-off/retail-toy-test-105.kui 2>/dev/null)
