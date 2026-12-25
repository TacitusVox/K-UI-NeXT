#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Host check of SCI3's CD music form against the delivered mode 66 engine
# (docs/cdda-sci3-port-spec.md section 6). A host test on a model, not a
# console result.
#
#   tests/run_sci3_cdda.sh [output directory] [sci3.c]
#
# Builds the delivered sci_stream.c and sci_sd_bus.c, and SCI3 with
# KUI_SCI3_SLICE, each with the CD music New resident's own defines
# (MODE66 below), on one model (tests/sci3_model.h), runs scenarios 1-30 of
# tests/test_sci3_cdda.c through both and compares the transcripts
# (tests/sci3_cdda_compare.py). Then SCI3's own checks, and the two compile
# checks of 6.4. Exits non-zero on any difference, failed check, model stop
# or compile check that does not end as it should.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/.." && pwd)
OUT=${1:-$REPO/build/sci3-cdda-host}
SCI3=${2:-$REPO/src/experimental/sci3/sci3.c}
SCI3=$(cd "$(dirname "$SCI3")" && pwd)/$(basename "$SCI3") # the runner works in OUT
SEEDS=${SCI3_CDDA_SEEDS:-256}
CC=${HOST_CC:-cc}
FLAGS="-std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer"
INC="-I$REPO/include -I$REPO/src/loader -I$REPO/src/dreamcast"
mkdir -p "$OUT"
OUT=$(cd "$OUT" && pwd)
status=0

# The CD music New resident's defines: the compile of resident/src/loader/
# sci_stream.o in the delivered standard reader's dry run
# (docs/evidence/cdda-sci3-port/recipe/make-n/delivered.txt line 31), less
# the build label and the three embedded-file paths.
MODE66="-DKUI_RETAIL_FAST_IO=1 -DKUI_RETAIL_OBSERVE=0 -DKUI_RETAIL_LOW_RESIDENT=1 -DKUI_RETAIL_STARTUP_TRACE=0 \
 -DKUI_RETAIL_SONIC_STACK_TEST=0 -DKUI_GAME_RAM_PATCHES_STAGE=0 -DKUI_ON_CONSOLE=1 -DKUI_RETAIL_SCI_DIAGNOSTIC=0 \
 -DKUI_SCI_DMA_PACED=0 -DKUI_SCI_DMA_REUSE_TDRE=0 -DKUI_GENERAL_SCI_RESUME_FIX=1 -DKUI_RETAIL_NATIVE_DISC_CHECK=1 \
 -DKUI_RETAIL_NATIVE_DRIVE_STATE=1 -DKUI_VMU_MAPLE_OBSERVE=1 -DKUI_VMU_READONLY_PROOF=0 -DKUI_VMU_MAPLE_PROFILE=1 \
 -DKUI_VMU_NATIVE_HEAP_PROBE=1 -DKUI_VMU_NATIVE_PASSIVE_PROBE=1 -DKUI_VMU_NATIVE_READONLY_PROBE=1 \
 -DKUI_VMU_NATIVE_PERSISTENT_PROBE=1 -DKUI_VMU_NATIVE_CACHED_CODE=1 -DKUI_VMU_NATIVE_CACHE_PROBE=1 \
 -DKUI_NATIVE_STAGE_FAST_CRC=1 -DKUI_NATIVE_STAGE_FAST_SCAN=1 -DKUI_NATIVE_CACHED_EXTENT=1 \
 -DKUI_NATIVE_CACHED_RESOLUTION=1 -DKUI_VMU_NATIVE_BACKGROUND=1 -DKUI_RETAIL_NATIVE_HYBRID=1 \
 -DKUI_NATIVE_READER_DIAGNOSTIC=1 -DKUI_NATIVE_COOP_PUMP=1 -DKUI_NATIVE_REQUEST_TIMING=1 -DKUI_NATIVE_IRQ_REARM=1 \
 -DKUI_NATIVE_LOADER_TIMELINE=1 -DKUI_NATIVE_SDK_SCI_ROUTE=1 -DKUI_NATIVE_READAHEAD=1 -DKUI_NATIVE_SDK_SCI_STRUCTURAL=1 \
 -DKUI_NATIVE_DUAL_READERS=1 -DKUI_NATIVE_SPLIT_CONTROLLER_ISOLATION=1 -DKUI_NATIVE_SPLIT_CONTROLLER_GENERAL=1 \
 -DKUI_NATIVE_GENERAL_LEAN_LAYOUT=1 -DKUI_NATIVE_SPLIT_CONTROLLER_PREFETCH=1 -DKUI_NATIVE_SPLIT_CONTROLLER_STREAM_GUARD=1 \
 -DKUI_NATIVE_BACKGROUND_COMPACT=1 -DKUI_NATIVE_BACKGROUND_MAP160=1 -DKUI_NATIVE_TOY_MOVIE_CAPTURE=1 \
 -DKUI_TOY_TEST_BUILD=1 -DKUI_NATIVE_TOY_PLAYBACK_CAPTURE=1 -DKUI_TOY_SUITE_MODE=66 -DKUI_TOY_CDDA_PAGE=1 \
 -DKUI_RETAIL_TRANSPORT=1 -DKUI_RETAIL_MANIFEST_SLOTS=160 -DKUI_RETAIL_ASYNC=1 -DKUI_RETAIL_GD_ASYNC=1 \
 -DKUI_SCI_SD_NO_BLOCK=1 -DKUI_BUILD_ID=\"host\""
OLD="$MODE66 -DOLD_DRIVER -DKUI_RETAIL_ASYNC_TEST=1 -DKUI_SCI_STREAM_TEST=1 -DKUI_SCI_SD_TEST=1"
NEW="$MODE66 -DKUI_SCI3=1 -DKUI_SCI3_SLICE=1 -DSCI3_HOST -DSCI3_HOST_STREAM"
# The save worker's card code, as the stage compiles it: of the stage's
# defines only KUI_RETAIL_FAST_IO and KUI_ON_CONSOLE are read by these files
# (KUI_ON_CONSOLE only by sd_reader.c's console functions, which the save
# does not call; they are left out here).
WORKER="$REPO/src/loader/sd_reader.c $REPO/src/loader/vmu_backing.c $REPO/src/dreamcast/sci_sd_storage.c"

build() { # name, flags, sources...
    name=$1; flags=$2; shift 2
    # shellcheck disable=SC2086
    $CC $FLAGS -c -DKUI_RETAIL_FAST_IO=1 $INC $WORKER 2>"$OUT/$name.worker.err" || { cat "$OUT/$name.worker.err"; return 1; }
    mkdir -p "$OUT/$name.objects"
    mv sd_reader.o vmu_backing.o sci_sd_storage.o "$OUT/$name.objects/"
    # shellcheck disable=SC2086
    $CC $FLAGS $flags $INC "$@" "$OUT/$name.objects/"*.o -o "$OUT/$name"
}
cd "$OUT"
echo "-- CD music form (mode 66) --"
build cdda-old "$OLD" "$REPO/src/loader/sci_stream.c" "$REPO/src/loader/sci_sd_bus.c" "$HERE/test_sci3_cdda.c"
build cdda-new "$NEW" "$SCI3" "$HERE/test_sci3_cdda.c"
if ! "$OUT/cdda-old" same "$SEEDS" > "$OUT/cdda-old.same.txt" 2> "$OUT/cdda-old.same.err"; then
    echo "STOP  cdda-old: $(head -n 1 "$OUT/cdda-old.same.err" | cut -c1-200)"
    status=1
fi
if ! "$OUT/cdda-new" same "$SEEDS" > "$OUT/cdda-new.same.txt" 2> "$OUT/cdda-new.same.err"; then
    echo "STOP  cdda-new: $(head -n 1 "$OUT/cdda-new.same.err" | cut -c1-200)"
    status=1
fi
if [ "$status" -eq 0 ]; then
    if python3 "$HERE/sci3_cdda_compare.py" "$OUT/cdda-old.same.txt" "$OUT/cdda-new.same.txt" > "$OUT/compare.txt"; then
        echo "$(cat "$OUT/compare.txt") ($SEEDS seeds)"
    else
        head -n 40 "$OUT/compare.txt" | grep -v ' blocks differ: '
        grep ' blocks differ: ' "$OUT/compare.txt"
        status=1
    fi
fi
if "$OUT/cdda-new" own > "$OUT/cdda-new.own.txt" 2>&1; then
    sed "s/^/      /" "$OUT/cdda-new.own.txt"
    echo "PASS  cdda-new own checks"
else
    grep -v '^ok ' "$OUT/cdda-new.own.txt" | head -n 3 | cut -c1-200
    echo "FAIL  cdda-new own checks"
    status=1
fi

echo "-- compile checks (6.4) --"
# shellcheck disable=SC2086
check_error() { # what, expected text, flags
    what=$1; text=$2; shift 2
    if $CC -std=c11 -fsyntax-only "$@" $INC "$SCI3" > "$OUT/check.err" 2>&1; then
        echo "FAIL  $what: compiled"
        status=1
    elif grep -q "#error \"$text" "$OUT/check.err" && [ "$(grep -c 'error:' "$OUT/check.err")" -eq 1 ]; then
        echo "PASS  $what: stops with \"$text...\""
    else
        echo "FAIL  $what: $(grep -m 1 'error:' "$OUT/check.err" | cut -c1-200)"
        status=1
    fi
}
# shellcheck disable=SC2086
check_error "mode 66 without KUI_SCI3_SLICE" "SCI3 in the CD music low reader needs KUI_SCI3_SLICE" \
    $MODE66 -DKUI_SCI3=1 -DSCI3_HOST -DSCI3_HOST_STREAM
# shellcheck disable=SC2086
check_error "KUI_SCI3_SLICE with Toy mode 65" "SCI3's CD music form is copied from Toy suite mode 66 only" \
    $(echo "$MODE66" | sed 's/KUI_TOY_SUITE_MODE=66/KUI_TOY_SUITE_MODE=65/') -DKUI_SCI3=1 -DKUI_SCI3_SLICE=1 -DSCI3_HOST -DSCI3_HOST_STREAM
exit $status
