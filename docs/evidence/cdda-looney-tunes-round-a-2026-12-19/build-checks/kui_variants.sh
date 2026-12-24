#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Looney Tunes round A, checks 7 and 8: K-UI variants built in one worktree WT with one build ID
# (../../cdda-group-e-round-1/kui_build.sh), keeping each make log, package and object set.
#   on    the commit's defaults        off   GUI_HOOK_ENTRY_ROOT=0 GUI_CRT_ZERO_BSS=0
#   hook  GUI_CRT_ZERO_BSS=0           crt   GUI_HOOK_ENTRY_ROOT=0
#   base  WT checked out at 7ad39aa8 (design M's K-UI source), then back to BRANCH
# usage: SCRATCH=DIR ID=BUILD_ID BRANCH=NAME kui_variants.sh WT VARIANT...
set -e
S=${SCRATCH:?}; WT=$(readlink -f "$1"); shift; ID=${ID:?}; KB=$WT/docs/evidence/cdda-group-e-round-1/kui_build.sh
one() { n=$1; shift
  SCRATCH=$S bash "$KB" "$WT" "$ID" "$S/kui-$n" "$@" > "$S/kui-$n.out" 2>&1 || { echo "$n FAILED"; return 1; }
  rm -rf "${S:?}/objs/$n"; mkdir -p "$S/objs/$n"
  (cd "$WT/build" && find . -name "*.o" -print0 | tar --null -cf - -T - ) | tar -xf - -C "$S/objs/$n"
  echo "$n done $(sha256sum "$S/kui-$n/runtime.kui" | cut -c1-16)"; }
for v in "$@"; do
  case $v in
    on) one on ;;
    off) one off GUI_HOOK_ENTRY_ROOT=0 GUI_CRT_ZERO_BSS=0 ;;
    hook) one hook GUI_CRT_ZERO_BSS=0 ;;
    crt) one crt GUI_HOOK_ENTRY_ROOT=0 ;;
    base) git -C "$WT" checkout -q --detach 7ad39aa8; one base; git -C "$WT" checkout -q "${BRANCH:?}" ;;
  esac
done
