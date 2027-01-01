#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# A failed block on a card that answers late: every read must end
# (docs/late-reread-fix.md). Host tests on a model, not a console result.
#
#   tests/run_late_reread.sh [output directory]
#
# The CD music low reader's own scheduler (tests/test_late_reread.c, Toy
# suite mode 66) on SCI3 and on the old driver, each with the fix
# (KUI_LATE_REREAD_FIX=1: every read ends) and without it (the fault must
# show, or this test no longer plays it). Then the stand-alone reader, which
# does not slice the card's waits, without the fix: every read ends.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/.." && pwd)
OUT=${1:-$REPO/build/late-reread}
CC=${HOST_CC:-cc}
mkdir -p "$OUT"
OUT=$(cd "$OUT" && pwd)
cd "$REPO"
FLAGS="-std=c11 -O2 -g -Wall -Wextra -Werror -ffunction-sections -fdata-sections -fsanitize=undefined \
 -fno-sanitize-recover=all -fno-omit-frame-pointer -fno-pie -no-pie -Iinclude -Isrc/loader -Itests -Wl,--gc-sections"
# toy-suite-sdk-liveness-host-test's definitions for mode 66
# (Makefile.vmu-native-toy-suite).
LOW="-DKUI_NATIVE_READER_DIAGNOSTIC=1 -DKUI_RETAIL_NATIVE_HYBRID=1 -DKUI_SCI_SD_NO_BLOCK=1 \
 -DKUI_GENERAL_SCI_RESUME_FIX=1 -DKUI_RETAIL_NATIVE_DISC_CHECK=1 -DKUI_RETAIL_NATIVE_DRIVE_STATE=1 \
 -DKUI_RETAIL_ASYNC_TEST=1 -DKUI_SCI_STREAM_TEST=1 -DKUI_RETAIL_ASYNC=1 -DKUI_RETAIL_GD_ASYNC=1 \
 -DKUI_RETAIL_TRANSPORT=1 -DKUI_NATIVE_REQUEST_TIMING=1 -DKUI_NATIVE_COOP_PUMP=1 -DKUI_NATIVE_IRQ_REARM=1 \
 -DKUI_NATIVE_LOADER_TIMELINE=1 -DKUI_NATIVE_SDK_SCI_ROUTE=1 -DKUI_NATIVE_SDK_SCI_STRUCTURAL=1"
MODE66="$LOW -DKUI_VMU_NATIVE_BACKGROUND=1 -DKUI_NATIVE_READAHEAD=1 -DKUI_NATIVE_READAHEAD_AUX_HOST_TEST=1 \
 -DKUI_NATIVE_TOY_MOVIE_CAPTURE=1 -DKUI_NATIVE_TOY_PLAYBACK_CAPTURE=1 -DKUI_TOY_SUITE_MODE=66 \
 -DKUI_CD_EDC_CACHED_PAIR=1 -DKUI_NATIVE_DUAL_READERS=1 -DKUI_NATIVE_SPLIT_CONTROLLER_ISOLATION=1 \
 -DKUI_NATIVE_SPLIT_CONTROLLER_GENERAL=1 -DKUI_NATIVE_SPLIT_CONTROLLER_PREFETCH=1 -DKUI_VMU_NATIVE_CACHED_CODE=1 \
 -DKUI_VMU_NATIVE_PERSISTENT_PROBE=1 -DKUI_NATIVE_GENERAL_LEAN_LAYOUT=1 -DKUI_NATIVE_BACKGROUND_COMPACT=1"
ALONE="$LOW -DKUI_ON_CONSOLE=1 -DKUI_RETAIL_LOW_RESIDENT=1 -DKUI_NATIVE_STANDALONE_READER=1 \
 -DKUI_NATIVE_STANDALONE_STRUCTURAL=1"
CORE="src/core/retail_cursor.c src/core/retail_image.c src/core/retail_gd.c"
AUX="src/loader/native_readahead_aux.c src/core/native_readahead_cache.c src/core/hash.c src/core/data.c"
# The model's own claim, release and health stand in for SCI3's, as in
# tests/run_sci3_demand.py.
MODEL="-include tests/sci3_demand_model.h -Dkui_sci_sd_healthy=sci3_demand_old_model_healthy"
SCI3="-DSCI3_HOST=1 -DSCI3_HOST_REGION=1 -DKUI_SCI3=1 -Dkui_sci_sd_acquire=sci3_real_acquire -Dkui_sci_sd_release=sci3_real_release"
status=0

build() { # name, test file, definitions, driver (old or sci3), the driver's own, sources...
    name=$1; test=$2; defs=$3; driver=$4; own=$5; shift 5
    mkdir -p "$OUT/$name.o"
    first=; second=src/loader/sci_stream.c
    if [ "$driver" = sci3 ]; then first=$MODEL; second="$SCI3 src/experimental/sci3/sci3.c"; fi
    # shellcheck disable=SC2086
    $CC $FLAGS $defs $first -c "$test" -o "$OUT/$name.o/test.o"
    # shellcheck disable=SC2086
    $CC $FLAGS $defs $own $second -c -o "$OUT/$name.o/driver.o"
    # shellcheck disable=SC2086
    $CC $FLAGS $defs "$@" "$OUT/$name.o/test.o" "$OUT/$name.o/driver.o" -o "$OUT/$name"
}
ends() { # name: every read must end
    if "$OUT/$1" > "$OUT/$1.txt" 2>&1; then echo "PASS  $1: $(grep 'reads ended' "$OUT/$1.txt")"
    else echo "FAIL  $1: $(tail -n 2 "$OUT/$1.txt")"; status=1; fi
}
shows() { # name: the fault must show
    if "$OUT/$1" > "$OUT/$1.txt" 2>&1; then echo "FAIL  $1: the fault does not show"; status=1
    elif grep -q '^ENDLESS' "$OUT/$1.txt"; then
        echo "PASS  $1: shows the fault, $(tail -n 1 "$OUT/$1.txt")"
        echo "      first: $(grep -m 1 '^ENDLESS' "$OUT/$1.txt" | cut -c9-)"
    else echo "FAIL  $1: $(tail -n 2 "$OUT/$1.txt")"; status=1; fi
}
for driver in sci3 old; do
    slice=; if [ "$driver" = sci3 ]; then slice=-DKUI_SCI3_SLICE=1; fi
    for fix in 0 1; do
        # shellcheck disable=SC2086
        build "cdda-$driver-fix$fix" tests/test_late_reread.c "$MODE66" "$driver" \
            "$slice -DKUI_LATE_REREAD_FIX=$fix" src/loader/retail_async.c $CORE $AUX &
    done
done
for driver in sci3 old; do
    # shellcheck disable=SC2086
    build "alone-$driver-fix0" tests/test_late_reread_alone.c "$ALONE" "$driver" \
        "-DKUI_LATE_REREAD_FIX=0" src/loader/retail_async.c $CORE &
done
# As delivered: SCI3 with runs (tests/run_bgrun_demand.py's units).
# shellcheck disable=SC2086
build alone-sci3-runs-fix0 tests/test_late_reread_alone.c "$ALONE -DKUI_BG_RUN=1" sci3 \
    "-DKUI_LATE_REREAD_FIX=0 -Dkui_sci_run_next=bgrun_inner_run_next" src/loader/retail_async.c $CORE &
wait
echo "-- the CD music low reader: waits in slices --"
for driver in sci3 old; do shows "cdda-$driver-fix0"; ends "cdda-$driver-fix1"; done
echo "-- the stand-alone reader: whole waits --"
for reader in sci3 sci3-runs old; do ends "alone-$reader-fix0"; done
exit $status
