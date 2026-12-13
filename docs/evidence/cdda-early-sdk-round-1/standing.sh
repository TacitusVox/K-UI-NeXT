#!/bin/bash
# Early SDK round 1, check 8's host and linked parts, run in the clean worktree (REPO) where build.sh built
# build/esdk-new. Writes standing.txt, test-game.txt, linked-check-make.log and linked-check-after-relocate.log
# into OUT. The make target stops at the known test_toy_cdda_page_relocate.c:135; its remaining steps then run by
# hand as earlier rounds ran them, and test_toy_route_rebind_linked.py once more given this build's sizes.
# usage: standing.sh OUT IMAGE_BYTES RECORD_MOST STAGE_END
R=${REPO:?clean worktree}; O=${1:?}; IMG=${2:?}; REC=${3:?}; END=${4:?}
cd "$R" || exit 1; export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
B=build/esdk-new; L=2e92c839c1aa
run() { echo "\$ $*"; "$@" 2>&1; echo rc=$?; }
{ run make test-game-vga; run make test-game-tv60; run make test-game-low-keep; run make test-game-port-split; } > $O/test-game.txt
{ run python3 tests/test_stage_tv60.py --build $B
  run python3 tests/test_stage_memory_fit.py --build $B
  run python3 tests/test_stage_low_keep.py --build $B
  run python3 tests/test_stage_distribution.py
  run python3 docs/evidence/cdda-unreal-round-2/stack_depth.py $B; } > $O/standing.txt
{ echo "\$ make -f Makefile.vmu-native-toy-suite <the recipe> TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 BUILD_ID=$L BUILD=$B toy-wire-linked-check"
  make -f Makefile.vmu-native-toy-suite $(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt) \
    TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 \
    TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 \
    TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 \
    TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1 TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 \
    BUILD_ID=$L BUILD=$B toy-wire-linked-check 2>&1; echo rc=$?; } > $O/linked-check-make.log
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
  run python3 tests/test_toy_route_rebind_linked.py $B $IMG $REC $END; } > $O/linked-check-after-relocate.log
sha256sum $B/retail-toy-test-105.kui
