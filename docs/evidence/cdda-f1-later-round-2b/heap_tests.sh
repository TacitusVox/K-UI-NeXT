#!/bin/sh
# Round 2b check 3: the heap tests with the supplied originals, read in
# place (python3 -I), and a built reader. Usage: heap_tests.sh BUILD_DIR OUT
# with B2_CORPUS the corpus folder (games/<id>/1ST_READ.BIN). No game bytes
# are written.
set -u
W=$(cd "$(dirname "$0")/../../.." && pwd)
BUILD=$1; OUT=$2
G=${B2_CORPUS:?}/games
export KUI_HEAP_RESTART_BUILD=$BUILD
export KUI_UT_PAL_STARTUP=$G/1388-T15113D-50-UNREAL-TOURNAMENT/1ST_READ.BIN
# Not KUI_UT_US_STARTUP: the corpus's UT US file is not the row's image
# (round 2's README); its cases skip and say so.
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
cd "$W"
: > "$OUT"
rc=0
for t in direct call start routine restart; do
    [ -f tests/test_native_heap_$t.py ] || continue
    echo "== tests/test_native_heap_$t.py ($(basename "$BUILD"))" >> "$OUT"
    python3 -I tests/test_native_heap_$t.py -v >> "$OUT" 2>&1 || rc=1
done
echo "exit $rc" >> "$OUT"
sed "s#$G#\$B2_CORPUS/games#g; s#$W#\$W#g" "$OUT" > "$OUT.tmp" && mv "$OUT.tmp" "$OUT"
exit $rc
