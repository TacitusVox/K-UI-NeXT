#!/bin/bash
# The standard CD music reader, as docs/evidence/cdda-stream-ports-round-1/build.sh builds it with
# build_readers.sh's std switches (E1B, TOY_EXIT_J, TOY_R3_ROWS), with the recipe as a variable
# (docs/cdda-sci3-port-spec.md 5.1 and 7.2). The build folder must be new or empty: the New
# resident's sci_stream.o and its .d exist in both forms.
# usage: [RECIPE=Makefile...] [REPO=tree] build.sh BUILD_DIR LABEL|default [extra make vars...]
#   (a) RECIPE=Makefile.vmu-native-toy-suite-sci3-test build.sh build/sci3-a 78b9fec622e6 KUI_SCI3=0
#   (b) RECIPE=Makefile.vmu-native-toy-suite-sci3-test build.sh build/sci3-b 78b9fec622e6 KUI_SCI3=1
#   (c) RECIPE=Makefile.vmu-native-toy-suite-sci3-test build.sh build/sci3-c default KUI_SCI3=1
# LABEL "default" leaves BUILD_ID to the recipe: the commit's first 12 hex digits.
R=${REPO:-/home/user/K-UI-NeXT}
RECIPE=${RECIPE:-Makefile.vmu-native-toy-suite}
cd "$R" || exit 1
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
B=${1:?}; L=${2:?}; shift 2
if [ -e "$B" ] && [ -n "$(ls -A "$B")" ]; then echo "refused: $B is not empty" >&2; exit 2; fi
E1B="TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1 TOY_ZERO_TAIL_CACHED=1 TOY_ROUTE_BIND_CACHED=1 TOY_EARLY_P2_FORM3=1"
LABEL=; [ "$L" = default ] || LABEL="BUILD_ID=$L"
# shellcheck disable=SC2046,SC2086
make -f "$RECIPE" $(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt) \
  TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 \
  TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 \
  TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 \
  TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1 $E1B TOY_EXIT_J=1 TOY_R3_ROWS=1 \
  "$@" $LABEL BUILD="$B" "$B/retail-toy-test-105.kui"
