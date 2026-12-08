#!/bin/bash
# Fix 5b (docs/cdda-speed-devils-5b-spec.md): the build and its checks 1-4, in a clean worktree.
# usage: build.sh CODE_COMMIT SD_US_DIR SD_PAL_DIR SD_JP_DIR   (each holds 1ST_READ.BIN and IP.BIN)
# The worktree is the branch head (the tests commit after CODE_COMMIT; the build inputs are the
# same in both). The new reader is labelled with CODE_COMMIT's first 12 characters. The base
# recipe without TOY_MEMORY_FIT, at 8e900dc4b1a8's label, must give the delivered S bytes.
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
S=/tmp/claude-0/-home-user-K-UI-NeXT/ab916df9-0d73-5544-8f98-7ed71687a0dd/scratchpad; R=$S/5b; L=$R/logs; mkdir -p $L
EV=/home/user/K-UI-NeXT/docs/evidence
cd /home/user/K-UI-NeXT
U=$(git rev-parse $1); H=$(git rev-parse HEAD); US=$2; PAL=$3; JP=$4
[ -d $R/wt ] || git worktree add --detach $R/wt $H >/dev/null 2>&1; ln -sfn /home/user/K-UI-NeXT/.deps $R/wt/.deps
step() { name=$1; shift; "$@" > $L/$name.log 2>&1; rc=$?; [ $rc = 0 ] && echo "ok   $name" || echo "FAIL $name (exit $rc)"; }
SW="$(cat $EV/cdda-edc-study-2026-12-05/switches.txt)"
CDDA="make -f Makefile.vmu-native-toy-suite $SW TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1"
cd $R/wt; B12=${U:0:12}
echo "head $H; code commit $U; build $B12; inputs changed between them: $(git diff --name-only $U $H -- include src Makefile.vmu-native-toy-suite | wc -l)"
echo "worktree changes: $(git status --porcelain --untracked-files=no | wc -l)"
# Check 4: the base recipe without the switch gives the base reader's bytes.
step base $CDDA BUILD_ID=8e900dc4b1a8 BUILD=build/base build/base/retail-toy-test-105.kui
echo "base rebuilt:   $(sha256sum build/base/retail-toy-test-105.kui | cut -c1-64)"
echo "base delivered: $(sha256sum $EV/cdda-d1-s/retail-native-cdda-8e900dc4b1a8.kui | cut -c1-64)"
cmp -s build/base/retail-toy-test-105.kui $EV/cdda-d1-s/retail-native-cdda-8e900dc4b1a8.kui && echo "ok   base bytes equal" || echo "FAIL base bytes differ"
# The new reader.
step new $CDDA TOY_MEMORY_FIT=1 BUILD_ID=$B12 BUILD=build/new build/new/retail-toy-test-105.kui
echo "new: $(sha256sum build/new/retail-toy-test-105.kui | cut -c1-64) $(stat -c %s build/new/retail-toy-test-105.kui) bytes"
python3 tools/runtime_package.py verify build/new/retail-toy-test-105.kui
# Check 1: the host test against the three originals.
step host python3 tests/test_game_memory_fit.py $US/1ST_READ.BIN $US/IP.BIN $PAL/1ST_READ.BIN $PAL/IP.BIN $JP/1ST_READ.BIN $JP/IP.BIN
# Check 2: VGA.
step game-vga make test-game-vga
step vga-new python3 tools/check_native_test_vga.py build/new
# Check 3: the linked checks and the program sites.
step memfit-new python3 tests/test_stage_memory_fit.py --build build/new
step tv60-new python3 tests/test_stage_tv60.py --build build/new
step tv60-base python3 tests/test_stage_tv60.py --build build/base
step putback-new python3 tests/test_stage_hook_putback.py --build build/new
cc -std=c11 -O2 -Wall -Wextra -Werror -I include $EV/cdda-speed-devils-5b/sites.c src/core/vmu_native_program.c \
  src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_runtime.c src/core/vmu_native_heap.c \
  src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/hash.c src/core/data.c -o $R/sites
step sites-us $R/sites $US/1ST_READ.BIN 0xE198 0xE19E
step sites-pal $R/sites $PAL/1ST_READ.BIN 0xE33E
step sites-jp $R/sites $JP/1ST_READ.BIN 0xE178 0xE17E
for d in base new; do echo "$d stage end: $(sh-elf-nm build/$d/stage.elf | grep ' __retail_stage_bss_end$' | cut -c1-8)"; done
echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)"
echo done
