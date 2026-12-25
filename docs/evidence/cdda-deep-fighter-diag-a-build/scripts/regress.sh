#!/bin/bash
# Existing host tests that compile a touched file (spec 7: "Known failures at the base must fail the
# same way. No other test may fail."), run in TREE: the 24 Makefile host binaries that compile
# retail_async.c / retail_gd.c, the standalone demand structural run (its harness file gained the
# suite-main hook), the toy switch fingerprints, the stream-report linked test and its scope test,
# and fix A's standalone-disc-header-test target. usage: regress.sh TREE OUTFILE
T=$1; O=$2; cd $T || exit 1; source .deps/kos/environ.sh >/dev/null 2>&1
: > $O
run(){ n=$1; shift; "$@" > $O.$n.log 2>&1; r=$?; printf '%-40s rc=%d  %s\n' "$n" $r "$(tail -1 $O.$n.log | cut -c1-110)" >> $O; }
for t in armada-ce-stream-boot armada-ce-stream-boot-fixes armada-ce-stream-boot-adapt retail-gd-trace \
  retail-mount-trace retail-async retail-async-native-resume retail-async-native-bounds retail-async-native-hybrid \
  retail-async-ce retail-async-ce-slow retail-async-ce-vram retail-async-ce-window16 retail-async-ce-adapt \
  retail-async-ce-fast retail-async-ce-readahead retail-gd retail-gd-subcode retail-gd-async retail-gd-ce \
  retail-gd-ce-vram retail-gd-disc retail-gd-disc-async wwp-ce-stream-status; do
  run $t bash -c "make -B build/test-$t >/dev/null 2>&1 || { echo BUILD FAILED; exit 99; }; ASAN_OPTIONS=detect_leaks=0 ./build/test-$t"
done
run standalone-demand-structural python3 tools/run_native_standalone_demand.py --structural
run test-toy-test-switches make test-toy-test-switches
run stream-report-host-tests make -B -f Makefile.native-standalone-stream-report stream-report-host-tests
run standalone-disc-header-test make -B -f Makefile.native-standalone-general STANDALONE_DISC_HEADER=1 standalone-disc-header-test
