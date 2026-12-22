#!/bin/bash
# usage: build.sh WT NAME [make vars...]  (scratch: sizes only)
WT=$(readlink -f "$1"); NAME=$2; shift 2
cd "$WT" || exit 1
source /home/user/K-UI-NeXT/.deps/kos/environ.sh >/dev/null 2>&1
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH PYTHONDONTWRITEBYTECODE=1 MAKEFLAGS=-j4
E1B="TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1 TOY_ZERO_TAIL_CACHED=1 TOY_ROUTE_BIND_CACHED=1 TOY_EARLY_P2_FORM3=1"
EXTRA="TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1"
B=build/$NAME
args="$(cat /home/user/scratch/wt-c1/docs/evidence/cdda-edc-study-2026-12-05/switches.txt) $EXTRA $E1B TOY_EXIT_J=1 TOY_R3_ROWS=1 BUILD_ID=0c3dccf39d6a BUILD=$B"
make -f Makefile.vmu-native-toy-suite-sci3-test $args KUI_SCI3=1 "$@" $B/retail-toy-test-105.kui > /home/user/logs/$NAME.log 2>&1; rc=$?
echo "rc=$rc"; grep -n "error:\|Error \|warning:\|undefined reference\|overlaps\|will not fit\|ASSERT\|\*\*\*" /home/user/logs/$NAME.log | cut -c1-400 | head -40; ls -la $B/retail-toy-test-105.kui 2>/dev/null && sha256sum $B/retail-toy-test-105.kui $B/resident-sci.bin $B/native-ra-aux.bin $B/native-worker.bin 2>/dev/null
