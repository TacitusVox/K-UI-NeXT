#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Fix S5, check 3's existing tests (docs/cdda-s5-cached-route-bind-spec.md 7), unchanged, in TREE (commit 2) on the
# switch-off stage (build/s5-off, 84b6a23bde6c) and the new one (build/s5-new):
#   the fresh-discovery scope (tests/test_native_stage_discovery_scope.py) whole, and its model part alone
#     (audit(require_stack=False): the wrapper pin, its cases, its mutations and byte rejections);
#   the witness test (tests/test_games_native_witness.py);
#   the route's host tests: the late rule and the waiting route's finder (tests/test_native_sdk_sci_late.c) in
#     tests/run_native_exit_rules.sh's disccheck state (the CD music reader's), on its authored images and on the
#     five late originals given as KUI_TEST_LATE_<id> (read in place), and make -f Makefile.vmu-native-sdk-sci-route
#     sdk-sci-route-host-tests (the route's reader tests).
# usage: B2_CORPUS=... check3-existing.sh TREE OUT
T=$(readlink -f ${1:?}); O=$(readlink -f ${2:?}); mkdir -p $O; cd $T
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH ASAN_OPTIONS=detect_leaks=0
echo "# tree $(git rev-parse --short=12 HEAD) (worktree changes $(git status --porcelain --untracked-files=no | wc -l))"
for b in s5-off s5-new; do
  echo "== discovery scope test, whole, build/$b"; python3 tests/test_native_stage_discovery_scope.py --elf build/$b/stage.elf 2>&1 | tail -1; echo "rc ${PIPESTATUS[0]}"
  echo "== discovery scope test, its model part (audit with require_stack=False), build/$b"
  python3 -c "
import sys; sys.path[:0]=['tests','tools']; import test_native_stage_discovery_scope as t
r=t.audit('build/$b/stage.elf', require_stack=False)
print(r['status'], 'cases', r['actual_SH_cases'], 'mutations rejected', r['unsafe_mutation_rejections'], 'byte rejections', r['exact_wrapper_byte_rejections'])"; echo "rc $?"
done
echo "== witness test"; python3 tests/test_games_native_witness.py 2>&1 | grep -E 'line [0-9]+, in main|^ *assert|Error' | head -3; echo "rc ${PIPESTATUS[0]}"
base="-std=c11 -O1 -g -Wall -Wextra -Werror -Wpedantic -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie"
passive="$base -ffunction-sections -fdata-sections -Iinclude -Isrc/loader"
D="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1
 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1
 -DKUI_NATIVE_PD107_RAM_END=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_EARLY_P2_FORM2=1
 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_DISC_CHECK_PASS=1"
cc $passive $D tests/test_native_sdk_sci_late.c src/core/native_sdk_sci_family.c src/core/hash.c src/core/data.c -o $O/test-sdk-sci-late
set --; P=$(python3 -I -c "
import sys;sys.path.insert(0,sys.argv[1]);import corpus
c=corpus.load()
for i in sorted(c):
    n=c[i]['id'].split('-')[0]
    if n in ('425','1284','1285','206','207'): print(n+'='+c[i]['path'])" $T/docs/evidence/cdda-b2-study-2026-12-05)
while IFS= read -r a; do set -- "$@" "$a"; done <<< "$P"
echo "== disccheck test_native_sdk_sci_late.c with $# originals ($(for a; do printf '%s ' ${a%%=*}; done))"
$O/test-sdk-sci-late "$@" 2>&1 | sed "s#$B2_CORPUS#<corpus>#g" | tail -15; echo "rc ${PIPESTATUS[0]}"
echo "== make -f Makefile.vmu-native-sdk-sci-route sdk-sci-route-host-tests"
make -s -f Makefile.vmu-native-sdk-sci-route BUILD=$O/route sdk-sci-route-host-tests 2>&1 | tail -5; echo "rc ${PIPESTATUS[0]}"
