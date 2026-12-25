#!/bin/bash
# The new reader's recipe: room round 2's (docs/evidence/cdda-room-round-2-build/build.sh)
# with TOY_PORT_SPLIT=1. usage: build.sh BUILD_DIR LABEL [extra make vars...]
#   the new reader: build.sh build/ports-new 87b0cf7e4123 TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1
#   the baseline:   build.sh build/ports-off 99d6c6eb6b93 TOY_CDDA_SHARE=1
# REPO (default /home/user/K-UI-NeXT) is the tree to build in, for a clean worktree.
R=${REPO:-/home/user/K-UI-NeXT}
cd "$R" || exit 1
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
B=${1:?}; L=${2:?}; shift 2
make -f Makefile.vmu-native-toy-suite $(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt) \
  TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 \
  TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 \
  TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 \
  TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1 "$@" BUILD_ID=$L BUILD=$B $B/retail-toy-test-105.kui
