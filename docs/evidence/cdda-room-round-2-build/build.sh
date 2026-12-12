#!/bin/bash
# usage: build.sh BUILD_DIR LABEL [extra make vars...]
cd /home/user/K-UI-NeXT
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
B=${1:?}; L=${2:?}; shift 2
make -f Makefile.vmu-native-toy-suite $(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt) \
  TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 \
  TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 \
  TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 \
  TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1 "$@" BUILD_ID=$L BUILD=$B $B/retail-toy-test-105.kui
