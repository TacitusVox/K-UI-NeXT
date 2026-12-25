#!/bin/bash
# Room round 2: E1's standing host tests and its restart/start/routine tests on the supplied programs (read in place).
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
S=/tmp/claude-0/-home-user-K-UI-NeXT/ab916df9-0d73-5544-8f98-7ed71687a0dd/scratchpad/room2; L=$S/host
G=/tmp/claude-0/-home-user-K-UI-NeXT/ab916df9-0d73-5544-8f98-7ed71687a0dd/scratchpad/cdaudio-20nov/games
cd /home/user/K-UI-NeXT
PAL=$G/1388-T15113D-50-UNREAL-TOURNAMENT/1ST_READ.BIN
SDU=$G/1220-T17702N-SPEED-DEVILS/1ST_READ.BIN; SDE=$G/1218-T17702D-50-SPEED-DEVILS/1ST_READ.BIN
SDJ=$G/1219-T17702M-SPEED-DEVILS/1ST_READ.BIN; HEI=$G/550-T2202M-HEISEI-MAJANSOU/1ST_READ.BIN
SPO=$G/1217-T41704N-SPECOPS-OMEGA-SQUAD/1ST_READ.BIN; DOR=$G/094-T41802M-BOKU-DORAEMON/1ST_READ.BIN
RBT=$G/1096-6107747-RAYBLADE-TRIAL1/1ST_READ.BIN; RB=$G/1097-T42201M-RAYBLADE/1ST_READ.BIN
SEN=$G/1102-T38805M-SENGOKUTURB-FID/1ST_READ.BIN; PAC=$G/765-T1404N-MS-PAC-MAN-MAZE-MADNESS/1ST_READ.BIN
step() { name=$1; shift; "$@" > $L/$name.log 2>&1; rc=$?; [ $rc = 0 ] && echo "ok   $name" || echo "FAIL $name (exit $rc)"; }
NEW=build/room2-new
step restart-test-new env KUI_UT_PAL_STARTUP=$PAL KUI_V201_STARTUP=$PAC KUI_HEAP_RESTART_BUILD=$NEW python3 tests/test_native_heap_restart.py -v
step start-test-new env KUI_DORAEMON_STARTUP=$DOR KUI_RAYBLADE_TRIAL_STARTUP=$RBT KUI_RAYBLADE_STARTUP=$RB KUI_SENGOKU_STARTUP=$SEN KUI_HEAP_RESTART_BUILD=$NEW python3 tests/test_native_heap_start.py -v
step routine-test-new env KUI_HEISEI_STARTUP=$HEI KUI_SPECOPS_US_STARTUP=$SPO KUI_HEAP_RESTART_BUILD=$NEW python3 tests/test_native_heap_routine.py -v
step driver-restart env KUI_SD_US_STARTUP=$SDU KUI_SD_E_STARTUP=$SDE KUI_SD_J_STARTUP=$SDJ make -f Makefile.vmu-native-toy-suite BUILD=$S/host-s native-driver-restart-host-tests
for t in restart-test-new start-test-new routine-test-new; do
  echo "$t: $(grep -E '^(Ran|OK|FAILED)' $L/$t.log | tr '\n' ' ') skipped $(grep -c 'skipped' $L/$t.log)"; done
grep -h "start row\|UT row" $L/driver-restart.log | head -6
step heap-tests make -f Makefile.vmu-heap-test BUILD=$S/host-heap test
step placement make -f Makefile.vmu-native-compat BUILD=$S/host-compat native-placement-host-tests
step exit-rules sh tests/run_native_exit_rules.sh $S/host-exit-rules
tail -1 $L/exit-rules.log
step launch-check make test-games-native-cache
step hints make test-games-native-cache-hint
for t in heap-tests placement launch-check hints; do echo "$t: $(grep -E 'PASS|checks passed|OK' $L/$t.log | tail -3 | tr '\n' ' ' | cut -c1-300)"; done
git status --porcelain | head
echo done
