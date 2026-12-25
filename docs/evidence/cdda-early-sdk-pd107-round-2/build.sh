#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Early SDK pd 1.07 round 2 (docs/cdda-early-sdk-pd107-spec.md): the reader builds of this round, by the CART round's
# recipe (docs/evidence/cdda-early-sdk-cart-round/build.sh: the stream-ports recipe, TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1
# TOY_EARLY_SDK=1). Run in a clean worktree (REPO) at the round's reader-inputs commit or later, except "base".
#   new:  label 372697beaff9 (the reader's side), TOY_PD107=1   (the round's reader)
#   off:  label 8f3c7caca525, without TOY_PD107                  (must equal 8f3c7caca525's bytes, 8af84653...)
#   base: label 8f3c7caca525, at the CART fix's source 8f3c7cac   (check 1: must equal 8af84653...)
# usage: REPO=... build.sh [new|off|base ...]
R=${REPO:-/home/user/K-UI-NeXT}
P=/home/user/K-UI-NeXT/docs/evidence/cdda-stream-ports-round-1/build.sh
for one in ${@:-new off}; do
  case $one in
    new)  REPO=$R bash $P build/pd107-new 372697beaff9 TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 ;;
    off)  REPO=$R bash $P build/pd107-off 8f3c7caca525 TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 ;;
    base) REPO=$R bash $P build/cart-new 8f3c7caca525 TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 ;;
    *) echo "unknown build $one" >&2; exit 2 ;;
  esac || exit 1
done
cd "$R" && sha256sum $(ls build/pd107-new/retail-toy-test-105.kui build/pd107-off/retail-toy-test-105.kui \
  build/cart-new/retail-toy-test-105.kui 2>/dev/null)
