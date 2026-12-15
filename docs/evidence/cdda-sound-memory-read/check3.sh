#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The sound-memory read, check 3 (docs/cdda-sound-memory-read-spec.md 6, 7): host cases, in TREE (commit 2):
#   the new tests: the sound map on its bus/SR model with the GD service in front (native-gd-sound-host-test), the
#   sixteen mutations (native-gd-sound-mutation-check);
#   the existing ones, unchanged: retail_gd (build/test-retail-gd, -gd-async, -gd-subcode), retail_pace
#   (build/test-retail-pace and tests/test_retail_pace.py), the CD music output's host test (toy-cdda-output-host-test,
#   its nine ways), and the heap tests (round 2b's heap_tests.sh with the new reader's build, the originals read in
#   place).
# usage: B2_CORPUS=... check3.sh TREE OUT_DIR
T=$(readlink -f ${1:?}); O=$(readlink -f ${2:?}); mkdir -p $O; cd $T
H=$T/docs/evidence; export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH ASAN_OPTIONS=detect_leaks=0
echo "# tree $(git rev-parse --short=12 HEAD) (worktree changes $(git status --porcelain --untracked-files=no | wc -l))"
run() { echo "== $*"; "$@" > $O/last.log 2>&1; rc=$?; tail -${TAILN:-2} $O/last.log; echo "rc $rc"; }
run make -s -f Makefile.vmu-native-toy-suite BUILD=$O/host native-gd-sound-host-test
TAILN=18 run make -s -f Makefile.vmu-native-toy-suite BUILD=$O/host native-gd-sound-mutation-check
run make -s build/test-retail-gd build/test-retail-gd-async build/test-retail-gd-subcode build/test-retail-pace
for t in test-retail-gd test-retail-gd-async test-retail-gd-subcode test-retail-pace; do run ./build/$t; done
run python3 tests/test_retail_pace.py
TAILN=1 run make -s -f Makefile.vmu-native-toy-suite BUILD=$O/output toy-cdda-output-host-test
grep -c 'passed\|PASS\|ok' $O/last.log | sed 's/^/output test lines reporting a pass: /'
echo "== heap tests (round 2b's heap_tests.sh, build/snd-new)"
bash $H/cdda-f1-later-round-2b/heap_tests.sh $T/build/snd-new $O/heap.txt > /dev/null 2>&1; echo "rc $?"
grep -E '^(==|Ran|OK|FAILED|exit)' $O/heap.txt
