#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# pd 1.07 round 3 (docs/cdda-early-sdk-pd107-round-3-spec.md): the reader builds of this round, by round 2's recipe
# (the stream-ports recipe with TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1). Run in a clean
# worktree (REPO) at the round's reader-inputs commit, except "base".
#   new:  label 36dda6dc085a (the reader's side), TOY_PD107_RAM_END=1 as well   (the round's reader)
#   off:  label 372697beaff9, without TOY_PD107_RAM_END                          (check 2: must equal df4e520a...)
#   base: label 372697beaff9, at round 2's reader-inputs commit 3ec361b0         (check 1: must equal df4e520a...)
# usage: REPO=... build.sh [new|off|base ...]
R=${REPO:-/home/user/K-UI-NeXT}
P=/home/user/K-UI-NeXT/docs/evidence/cdda-stream-ports-round-1/build.sh
for one in ${@:-new off}; do
  case $one in
    new)  REPO=$R bash $P build/ramend-new 36dda6dc085a TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 ;;
    off)  REPO=$R bash $P build/ramend-off 372697beaff9 TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 ;;
    base) REPO=$R bash $P build/pd107-new 372697beaff9 TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 ;;
    *) echo "unknown build $one" >&2; exit 2 ;;
  esac || exit 1
done
cd "$R" && sha256sum $(ls build/ramend-new/retail-toy-test-105.kui build/ramend-off/retail-toy-test-105.kui \
  build/pd107-new/retail-toy-test-105.kui 2>/dev/null)
