#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# S5 spec prototype builds (docs/cdda-s5-cached-route-bind-spec.md, evidence README): S1's recipe
# (docs/evidence/cdda-s1-zero-tail-cache/build.sh new: A1's flags plus TOY_ZERO_TAIL_CACHED=1) with or without
# TOY_ROUTE_BIND_CACHED=1, in a scratch tree (REPO). Prototype only: nothing built here is delivered.
#   s1 LABEL:  S1's recipe (check 1's switch-off build; with label 84b6a23bde6c it must give cd62a170...affc)
#   s5 LABEL:  S1's recipe with TOY_ROUTE_BIND_CACHED=1
# usage: REPO=... build.sh s1|s5 LABEL
R=${REPO:?set REPO}
P=$R/docs/evidence/cdda-stream-ports-round-1/build.sh
F="TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1 TOY_ZERO_TAIL_CACHED=1"
case $1 in
  s1) REPO=$R bash $P build/s5p-s1 ${2:?label} $F ;;
  s5) REPO=$R bash $P build/s5p-s5 ${2:?label} $F TOY_ROUTE_BIND_CACHED=1 ;;
  *) echo "unknown build $1" >&2; exit 2 ;;
esac || exit 1
cd "$R" && sha256sum build/s5p-$1/retail-toy-test-105.kui
