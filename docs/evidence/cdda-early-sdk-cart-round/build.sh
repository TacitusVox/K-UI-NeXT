#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Early SDK CART fix (docs/cdda-early-sdk-cart-spec.md): the reader builds of this round, by round 1's recipe
# (docs/evidence/cdda-early-sdk-round-1/build.sh: the stream-ports recipe, TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1).
# Run in a clean worktree (REPO) at the round's stage commit or later, except "base", at round 1's source.
#   new:  label 8f3c7caca525, TOY_EARLY_SDK=1   (the round's reader)
#   off:  label 87b0cf7e4123, switch off        (must equal 87b0cf7e4123's delivered bytes, 971504bf...)
#   base: label 2e92c839c1aa, TOY_EARLY_SDK=1   (at round 1's source: must equal 2e92c839c1aa's bytes, 2fa4d805...)
# usage: REPO=... build.sh [new|off|base ...]
R=${REPO:-/home/user/K-UI-NeXT}
P=/home/user/K-UI-NeXT/docs/evidence/cdda-stream-ports-round-1/build.sh
for one in ${@:-new off}; do
  case $one in
    new)  REPO=$R bash $P build/cart-new 8f3c7caca525 TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 ;;
    off)  REPO=$R bash $P build/cart-off 87b0cf7e4123 TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 ;;
    base) REPO=$R bash $P build/esdk-new 2e92c839c1aa TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 ;;
    *) echo "unknown build $one" >&2; exit 2 ;;
  esac || exit 1
done
cd "$R" && sha256sum $(ls build/cart-new/retail-toy-test-105.kui build/cart-off/retail-toy-test-105.kui \
  build/esdk-new/retail-toy-test-105.kui 2>/dev/null)
