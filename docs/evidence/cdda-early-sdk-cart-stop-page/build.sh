#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# CART GD stop page (docs/cdda-early-sdk-cart-stop-page-spec.md section 2): the round's recipe
# (docs/evidence/cdda-stream-ports-round-1/build.sh with TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1),
# one switch added. Run in a clean worktree (REPO) at the page's source commit 990176ee or later.
#   stop: label 990176ee5645, TOY_GD_STOP_PAGE=1   (the new reader)
#   off:  label 8f3c7caca525, switch off           (must equal 8f3c7caca525's delivered bytes, 8af84653...)
# usage: REPO=... build.sh [stop|off ...]
R=${REPO:-/home/user/K-UI-NeXT}
P=/home/user/K-UI-NeXT/docs/evidence/cdda-stream-ports-round-1/build.sh
for one in ${@:-off stop}; do
  case $one in
    stop) REPO=$R bash $P build/cart-stop 990176ee5645 TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_GD_STOP_PAGE=1 ;;
    off)  REPO=$R bash $P build/cart-off 8f3c7caca525 TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 ;;
    *) echo "unknown build $one" >&2; exit 2 ;;
  esac || exit 1
done
cd "$R" && sha256sum $(ls build/cart-off/retail-toy-test-105.kui build/cart-stop/retail-toy-test-105.kui 2>/dev/null)
