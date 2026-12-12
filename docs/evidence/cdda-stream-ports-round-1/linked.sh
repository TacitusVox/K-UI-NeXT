#!/bin/bash
# Spec 6.4's toy-wire-linked-check on the new build: the make target (stops at the known
# test_toy_cdda_page_relocate.c:135), then the target's remaining steps by hand as room round 2
# ran them, then test_toy_route_rebind_linked.py given the sizes 30656 2688 and the new stage end.
# usage: linked.sh BUILD_DIR LABEL END   (writes linked-check-make.log and linked-check-after-relocate.log here)
cd /home/user/K-UI-NeXT; export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
B=${1:?}; L=${2:?}; END=${3:?}; E=docs/evidence/cdda-stream-ports-round-1
{ echo "\$ make -f Makefile.vmu-native-toy-suite <the recipe> TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 BUILD_ID=$L BUILD=$B toy-wire-linked-check"
  make -f Makefile.vmu-native-toy-suite $(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt) \
    TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 \
    TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 \
    TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 \
    TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1 TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 \
    BUILD_ID=$L BUILD=$B toy-wire-linked-check 2>&1; echo rc=$?; } > $E/linked-check-make.log
run() { echo "+ $*"; "$@" 2>&1; echo rc=$?; }
{ run python3 tests/test_toy_wire_cached_stack.py $B/native-ra-aux.elf cached 0x700
  run python3 tests/test_toy_cdda_stack_bound.py $B --player $B/native-worker.elf $B/native _kui_toy_cdda_player_visit
  run python3 tests/test_toy_cdda_card_linked.py $B/native-worker.elf $B/native $B/native-ra-aux.elf
  run python3 tests/test_toy_cdda_card_linked.py --self-test $B/native-worker.elf $B/native $B/native-ra-aux.elf
  run python3 tests/test_toy_cdda_output_linked.py $B/native-worker.elf
  run python3 tests/test_toy_route_rebind_linked.py $B
  run python3 tests/test_toy_wire_linked_loops.py $B/native-ra-aux.elf
  run python3 tests/test_toy_wire_linked_ring.py $B/native-ra-aux.elf
  run python3 tests/test_toy_wire_linked_hot.py $B/native-ra-aux.elf
  run python3 tests/test_toy_wire_linked_copy.py $B/native-ra-aux.elf
  run python3 tests/test_toy_route_rebind_linked.py $B 30656 2688 $END; } > $E/linked-check-after-relocate.log
