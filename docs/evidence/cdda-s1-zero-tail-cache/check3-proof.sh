#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Fix S1, check 3's proof part (docs/cdda-s1-zero-tail-cache-spec.md 7): the existing host tests of the zero-tail
# proof, tests/test_vmu_native_program.c and tests/test_vmu_native_heap_start_row.c, unchanged, built and run as
# tests/run_native_exit_rules.sh builds them in its zerotail and disccheck states (the latter is the CD music
# reader's), on their authored images (no original). Nothing else of that script is run here.
# usage: check3-proof.sh TREE OUT
set -eu
T=$(readlink -f ${1:?}); O=$(readlink -f ${2:?}); mkdir -p $O; cd $T
base="-std=c11 -O1 -g -Wall -Wextra -Werror -Wpedantic -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie"
passive="$base -ffunction-sections -fdata-sections -Iinclude -Isrc/loader"
export ASAN_OPTIONS=detect_leaks=0
Z="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1
 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1
 -DKUI_NATIVE_PD107_RAM_END=1 -DKUI_NATIVE_ZERO_TAIL=1"
D="$Z -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_DISC_CHECK_PASS=1"
tail_check="src/core/vmu_native_program.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/hash.c"
echo "# tree $(git rev-parse --short=12 HEAD) (worktree changes $(git status --porcelain --untracked-files=no | wc -l))"
for state in zerotail disccheck; do flags=$([ $state = zerotail ] && echo "$Z" || echo "$D")
  cc $passive $flags tests/test_vmu_native_program.c src/core/vmu_native_program.c \
     src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/data.c \
     src/core/hash.c -o $O/test-program-zero-tail-$state
  echo "== $state test_vmu_native_program.c"; $O/test-program-zero-tail-$state; echo "rc $?"
  cc $passive $flags tests/test_vmu_native_heap_start_row.c $tail_check src/core/data.c -o $O/test-heap-start-row-$state
  echo "== $state test_vmu_native_heap_start_row.c"; $O/test-heap-start-row-$state; echo "rc $?"
done
