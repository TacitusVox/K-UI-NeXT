#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# pd 1.07 round 3, check 3 (docs/cdda-early-sdk-pd107-round-3-spec.md 5): the host cases (authored models), with the
# switch on and off, in a clean worktree at the delivered commit: the bottom transaction (Makefile.vmu-heap-test:
# heap-bottom, heap-bottom-pd107, heap-bottom-ramend), the stage placement, the prepared release check and its
# worker copy (Makefile.vmu-native-compat), and tests/run_native_exit_rules.sh in its eight states (the launch
# check's tests in tests/test_games_native_cache.c run in each).
# usage: SCRATCH=... check3.sh WORKTREE
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
W=$(readlink -f ${1:?}); O=${SCRATCH:?}/check3; mkdir -p $O; cd $W
step() { name=$1; shift; "$@" > $O/$name.log 2>&1; rc=$?; [ $rc = 0 ] && echo "ok   $name" || echo "FAIL $name (exit $rc)"; }
echo "commit $(git rev-parse HEAD); worktree changes: $(git status --porcelain --untracked-files=no | wc -l)"
step heap make -f Makefile.vmu-heap-test BUILD=$O/heap test
step placement make -f Makefile.vmu-native-compat BUILD=$O/compat native-placement-host-tests
step lifetime make -f Makefile.vmu-native-compat BUILD=$O/compat native-lifetime-prepared-host-tests native-heap-restart-free-host-tests
step exit-rules sh tests/run_native_exit_rules.sh $O/exit-rules
grep -h -E "checks|passed|PASS pd 1.07|== exit rules" $O/heap.log $O/placement.log $O/lifetime.log | grep -v "^ASAN" | cut -c1-200
grep -E "== exit rules|PASS pd 1.07|Exit rules:" $O/exit-rules.log | cut -c1-160
echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)"
