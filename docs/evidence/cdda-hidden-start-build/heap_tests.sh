#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Host check 3 (docs/cdda-hidden-start-study.md 7.6): the restart tests on the new reader's own linked worker, with the
# owner's programs read in place. ut_pal.py runs tests/test_native_heap_restart.py on Unreal Tournament (PAL) alone: the
# US program of its second row is not at hand, and without it that file skips. No program bytes are written.
# usage, from the tree: B2_CORPUS=<bundle> heap_tests.sh BUILD_DIR OUT
set -u
H=$(cd "$(dirname "$0")" && pwd); G=${B2_CORPUS:?}/games; export KUI_HEAP_RESTART_BUILD=$(readlink -f "$1"); OUT=$2
export KUI_MARIONETTE_STARTUP=$G/714-T2201M-MARIONETTE-HANDLER/1ST_READ.BIN
export KUI_UT_PAL_STARTUP=$G/1388-T15113D-50-UNREAL-TOURNAMENT/1ST_READ.BIN
export KUI_RIPPIN_STARTUP=$G/1017-MK-51010-RIPPIN-RIDERS/1ST_READ.BIN
export KUI_SNOW_STARTUP=$G/1173-MK-5101050-SNOW-SURFERS/1ST_READ.BIN
export KUI_SPECOPS2_STARTUP=$G/1216-T45004D-50-SPEC-OPS2-OMEGA-SQUAD/1ST_READ.BIN
export KUI_SPECOPS_US_STARTUP=$G/1217-T41704N-SPECOPS-OMEGA-SQUAD/1ST_READ.BIN
export KUI_HEISEI_STARTUP=$G/550-T2202M-HEISEI-MAJANSOU/1ST_READ.BIN
export KUI_DORAEMON_STARTUP=$G/094-T41802M-BOKU-DORAEMON/1ST_READ.BIN
export KUI_RAYBLADE_TRIAL_STARTUP=$G/1096-6107747-RAYBLADE-TRIAL1/1ST_READ.BIN
export KUI_RAYBLADE_STARTUP=$G/1097-T42201M-RAYBLADE/1ST_READ.BIN
export KUI_SENGOKU_STARTUP=$G/1102-T38805M-SENGOKUTURB-FID/1ST_READ.BIN
export KUI_V201_STARTUP=$G/765-T1404N-MS-PAC-MAN-MAZE-MADNESS/1ST_READ.BIN
export KUI_ROADSTERS_PAL_STARTUP=$G/1018-T22901D-50-ROADSTERS/1ST_READ.BIN
export KUI_ROADSTERS_US_STARTUP=$G/1019-T22901N-ROADSTERS-RC7/1ST_READ.BIN
export KUI_COOLBOARDERS_STARTUP=$G/169-6107174-COOL-BOARDERS-BURRRN/1ST_READ.BIN
rc=0; : > "$OUT"
for t in callers direct call start routine restart; do
  echo "== tests/test_native_heap_$t.py" >> "$OUT"
  python3 -I "tests/test_native_heap_$t.py" -v 2>&1 | sed "s#$G#\$B2_CORPUS/games#g" >> "$OUT"; [ "${PIPESTATUS[0]}" = 0 ] || rc=1
done
echo "== ut_pal.py (tests/test_native_heap_restart.py, Unreal Tournament PAL)" >> "$OUT"
python3 -I "$H/ut_pal.py" . -v 2>&1 | sed "s#$G#\$B2_CORPUS/games#g" >> "$OUT"; [ "${PIPESTATUS[0]}" = 0 ] || rc=1
echo "exit $rc" >> "$OUT"; exit $rc
