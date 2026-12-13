#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# CART lease (docs/cdda-early-sdk-cart-sound-buffer-study.md, "Spec: a 0x37000 lease for CART and Super
# Speed Racing"): the CART round's recipe (docs/evidence/cdda-stream-ports-round-1/build.sh with
# TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1) with the stop page and the new switch. Run in a clean
# worktree (REPO) at the reader commit be05b528 or later.
#   lease: label be05b52800ec, TOY_GD_STOP_PAGE=1 TOY_CART_LEASE=1   (the title reader)
#   stop:  label 990176ee5645, TOY_GD_STOP_PAGE=1, switch off        (must equal 990176ee5645's bytes, 9b3b42a8...)
# The switch-off comparisons of the other recipes are in outputs/check1-switch-off.txt.
# usage: REPO=... build.sh [lease|stop ...]
R=${REPO:-/home/user/K-UI-NeXT}
P=/home/user/K-UI-NeXT/docs/evidence/cdda-stream-ports-round-1/build.sh
for one in ${@:-stop lease}; do
  case $one in
    lease) REPO=$R bash $P build/cart-lease be05b52800ec TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_GD_STOP_PAGE=1 TOY_CART_LEASE=1 ;;
    stop)  REPO=$R bash $P build/cart-stop 990176ee5645 TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_GD_STOP_PAGE=1 ;;
    *) echo "unknown build $one" >&2; exit 2 ;;
  esac || exit 1
done
cd "$R" && sha256sum $(ls build/cart-stop/retail-toy-test-105.kui build/cart-lease/retail-toy-test-105.kui 2>/dev/null)
