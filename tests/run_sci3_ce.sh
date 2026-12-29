#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Host check of SCI3's Windows CE form (docs/wince-sci3.md) against the
# delivered CE engine. A host test on a model, not a console result.
#
#   tests/run_sci3_ce.sh [output directory] [sci3.c]
#
# 1. The two engines on one model, with the CD music modules' reader flags
#    (tests/test_sci3_ce.c): seeded readers' lives, call by call, compared by
#    tests/sci3_cdda_compare.py; then SCI3's own checks.
# 2. The Windows CE reader's whole suites with SCI3 in place of
#    sci_stream.c: tests/test_retail_async_ce_cdda.c (without and with the
#    PVR pieces, and with the PVR reads too) and
#    tests/test_armada_ce_stream_boot.c, on their own model with SCI3's
#    registers added (tests/sci3_demand_model.h). And the suite of the generic
#    module ce-boot.kui (docs/wince-loader-sci3.md): the same reader without
#    the music, with its 96-slot map, tests/test_retail_async_ce.c, without and
#    with the PVR pieces and reads; and seeded lives of that whole reader on
#    both drivers, with card and port faults, whose results must be the same
#    (tests/test_ce_loader_drivers.c).
# 3. The music by runs (docs/wince-music-runs.md): the music transport and
#    SCI3 on that model (tests/test_wince_music_runs.c).
# 4. The faster block check (KUI_CE_FAST_CHECK, docs/wince-card-stream-spec.md):
#    the engines, the generic module's suites and the seeded lives again with
#    it, against the same results; and that a receiver which ignores the
#    asked bit order gets no block through.
# SCI3_CE_WINDOW and SCI3_CE_ADAPT: another slow window (KUI_CE_SLOW_WINDOW,
# KUI_CE_SLOW_ADAPT) than the default 16 and 2.
# Exits non-zero on any difference, failed check or model stop.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/.." && pwd)
OUT=${1:-$REPO/build/sci3-ce-host}
SCI3=${2:-$REPO/src/experimental/sci3/sci3.c}
SCI3=$(cd "$(dirname "$SCI3")" && pwd)/$(basename "$SCI3")
SEEDS=${SCI3_CE_SEEDS:-512}
CC=${HOST_CC:-cc}
mkdir -p "$OUT"
OUT=$(cd "$OUT" && pwd)
cd "$REPO"
WARN="-std=c11 -O1 -g -Wall -Wextra -Werror"
SAN="-fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer"
INC="-Iinclude -Isrc/loader"
# The reader fixes of the CD music modules (Makefile.armada-stream's defaults).
READER="-DKUI_RETAIL_CE=1 -DKUI_RETAIL_TRANSPORT=1 -DKUI_RETAIL_ASYNC=1 -DKUI_RETAIL_GD_ASYNC=1 -DKUI_SCI_SD_NO_BLOCK=1 \
 -DKUI_CE_SCI_RESUME_FIX=1 -DKUI_CE_SCI_SLOW_AFTER_OVERRUN=1 -DKUI_CE_SCI_FAST_TAKE=1 \
 -DKUI_SCI_STREAM_SLOW_BLOCKS=${SCI3_CE_WINDOW:-16}u -DKUI_SCI_STREAM_SLOW_ADAPT=${SCI3_CE_ADAPT:-2} -DKUI_RETAIL_FAST_IO=1 -DKUI_RETAIL_LOW_RESIDENT=0"
# The suites' own flags: CE_CDDA_READER_FLAGS of the Makefile.
SUITE="$READER -DKUI_SCI3=1 -DKUI_RETAIL_ASYNC_TEST=1 -DKUI_SCI_STREAM_TEST=1 -DKUI_ARMADA_CE_STREAM_TRANSPORT_TEST=1 \
 -DKUI_ARMADA_CE_AUDIO_OBSERVE=1 -DKUI_ARMADA_CE_EXCERPT=1 -DKUI_ARMADA_CE_STREAM=1 -DKUI_WINCE_CDDA_BAM4=1 \
 -DKUI_WINCE_CDDA_BAM4_KERNEL=KUI_WINCE_CDDA_BAM4_KERNEL_VIRTUA_COP_2 -DKUI_ARMADA_CE_STREAM_EMERGENCY_PIO=1 \
 -DKUI_ARMADA_CE_STREAM_CHAIN=1 -DKUI_RETAIL_STARTUP_TRACE=0 -DKUI_RETAIL_SONIC_STACK_TEST=0"
# The generic module's: Makefile.dc's RETAIL_CE_SCIA_DEFS with KUI_CE_SCI3=1; the host keeps the whole wire map and
# validates with the 96 slots of the module.
GENERIC="$READER -DKUI_SCI3=1 -DKUI_RETAIL_ASYNC_SLOTS=96u -DKUI_RETAIL_ASYNC_TEST=1 -DKUI_SCI_STREAM_TEST=1 \
 -DKUI_RETAIL_STARTUP_TRACE=0 -DKUI_RETAIL_SONIC_STACK_TEST=0"
status=0

suite() { # name, test, sanitizers, flags, extra sources, the module's flags (the music's by default)
    name=$1; test=$2; flags="$WARN $3 -fno-pie -no-pie -pthread ${6:-$SUITE} $4 $INC"; extra=$5
    echo failed > "$OUT/$name.status"
    # shellcheck disable=SC2086
    {
        $CC $flags -DSCI3_HOST=1 -DSCI3_HOST_REGION=1 -Dkui_sci_sd_acquire=sci3_real_acquire -c "$SCI3" -o "$OUT/$name.sci3.o" &&
        $CC -D_GNU_SOURCE= $flags -include tests/sci3_demand_model.h -Dkui_sci_sd_healthy=sci3_demand_old_model_healthy \
            -c "$test" -o "$OUT/$name.test.o" &&
        $CC $flags "$OUT/$name.test.o" "$OUT/$name.sci3.o" src/loader/retail_async.c $extra src/core/retail_cursor.c \
            src/core/retail_image.c src/core/retail_gd.c -o "$OUT/$name" &&
        "$OUT/$name" && echo ok > "$OUT/$name.status"
    } > "$OUT/$name.txt" 2>&1 || true
}
suite reader tests/test_retail_async_ce_cdda.c "$SAN" "" "" &
suite reader-pvr tests/test_retail_async_ce_cdda.c "$SAN" "-DKUI_RETAIL_CE_VRAM_DMA=1" "" &
suite reader-pvr-read tests/test_retail_async_ce_cdda.c "$SAN" "-DKUI_RETAIL_CE_VRAM_DMA=1 -DKUI_RETAIL_CE_VRAM_READ=1" "" &
suite boot tests/test_armada_ce_stream_boot.c "-fsanitize=undefined -fno-omit-frame-pointer" "" src/loader/armada_ce_stream_trace.c &
suite generic tests/test_retail_async_ce.c "$SAN" "" "" "$GENERIC" &
suite generic-pvr-read tests/test_retail_async_ce.c "$SAN" "-DKUI_RETAIL_CE_VRAM_DMA=1 -DKUI_RETAIL_CE_VRAM_READ=1" "" "$GENERIC" &

FAST="$GENERIC -DKUI_CE_FAST_CHECK=1"
suite fast tests/test_retail_async_ce.c "$SAN" "" "" "$FAST" &
suite fast-pvr-read tests/test_retail_async_ce.c "$SAN" "-DKUI_RETAIL_CE_VRAM_DMA=1 -DKUI_RETAIL_CE_VRAM_READ=1" "" "$FAST" &
# 5. The RAM movie test (KUI_CE_FILM, docs/wince-ram-movie-test.md): the same suite, then its own.
suite film tests/test_retail_async_ce.c "$SAN" "-DKUI_RETAIL_CE_VRAM_DMA=1 -DKUI_RETAIL_CE_VRAM_READ=1 -DKUI_CE_FILM=1" "" "$FAST" &

loader() { # old, new or fast: the generic reader's lives on that driver
    flags="$WARN $SAN -fno-pie -no-pie -pthread $GENERIC -DKUI_RETAIL_CE_VRAM_DMA=1 -DKUI_RETAIL_CE_VRAM_READ=1 $INC"
    [ "$1" != fast ] || flags="$flags -DKUI_CE_FAST_CHECK=1"
    rest="src/loader/retail_async.c src/core/retail_cursor.c src/core/retail_image.c src/core/retail_gd.c"
    test=tests/test_ce_loader_drivers.c
    # shellcheck disable=SC2086
    if [ "$1" = old ]; then
        $CC $flags -UKUI_SCI3 "$test" src/loader/sci_stream.c $rest -o "$OUT/loader-old"
    else
        $CC $flags -DSCI3_HOST=1 -DSCI3_HOST_REGION=1 -Dkui_sci_sd_acquire=sci3_real_acquire -c "$SCI3" -o "$OUT/loader-$1.sci3.o" &&
        $CC -D_GNU_SOURCE= $flags -include tests/sci3_demand_model.h -Dkui_sci_sd_healthy=sci3_demand_old_model_healthy \
            -c "$test" -o "$OUT/loader-$1.test.o" &&
        $CC $flags "$OUT/loader-$1.test.o" "$OUT/loader-$1.sci3.o" $rest -o "$OUT/loader-$1"
    fi && "$OUT/loader-$1" "${SCI3_CE_LIVES:-300}" > "$OUT/loader-$1.txt" 2> "$OUT/loader-$1.err"
}
{ loader old > "$OUT/loader-old.log" 2>&1 || echo "driver old stopped" > "$OUT/loader-old.txt"; } &
{ loader new > "$OUT/loader-new.log" 2>&1 || echo "driver new stopped" > "$OUT/loader-new.txt"; } &
{ loader fast > "$OUT/loader-fast.log" 2>&1 || echo "driver fast stopped" > "$OUT/loader-fast.txt"; } &

echo "-- the two engines on one model --"
# shellcheck disable=SC2086
$CC $WARN $SAN $READER -DOLD_DRIVER -DKUI_RETAIL_ASYNC_TEST=1 -DKUI_SCI_STREAM_TEST=1 -DKUI_SCI_SD_TEST=1 $INC \
    src/loader/sci_stream.c src/loader/sci_sd_bus.c tests/test_sci3_ce.c -o "$OUT/ce-old"
# shellcheck disable=SC2086
$CC $WARN $SAN $READER -DKUI_SCI3=1 -DSCI3_HOST -DSCI3_HOST_STREAM $INC "$SCI3" tests/test_sci3_ce.c -o "$OUT/ce-new"
# shellcheck disable=SC2086
$CC $WARN $SAN $READER -DKUI_SCI3=1 -DKUI_CE_FAST_CHECK=1 -DSCI3_HOST -DSCI3_HOST_STREAM $INC "$SCI3" tests/test_sci3_ce.c -o "$OUT/ce-fast"
# The measuring module's: its tables come later (docs/wince-measuring-run.md).
# shellcheck disable=SC2086
$CC $WARN $SAN $READER -DKUI_SCI3=1 -DKUI_CE_FAST_CHECK=1 -DKUI_WCE_PROBE=3 -DSCI3_HOST -DSCI3_HOST_STREAM $INC "$SCI3" \
    tests/test_sci3_ce.c -o "$OUT/ce-late"
for v in old new fast late; do
    if ! "$OUT/ce-$v" same "$SEEDS" > "$OUT/ce-$v.same.txt" 2> "$OUT/ce-$v.same.err"; then
        echo "STOP  ce-$v: $(grep -m 1 . "$OUT/ce-$v.same.err" | cut -c1-200) $(grep -m 1 FAIL "$OUT/ce-$v.same.txt" || true)"
        status=1
    fi
done
if [ "$status" -eq 0 ]; then
    python3 tests/sci3_cdda_compare.py "$OUT/ce-old.same.txt" "$OUT/ce-new.same.txt" > "$OUT/compare.txt" || status=1
    head -n 30 "$OUT/compare.txt"
    if cmp "$OUT/ce-new.same.txt" "$OUT/ce-fast.same.txt" && cmp "$OUT/ce-new.same.txt" "$OUT/ce-late.same.txt"; then echo "PASS  with the faster check every call's result is the same"
    else echo "FAIL  the faster check changes a result"; status=1; fi
fi
for v in new fast late; do
    "$OUT/ce-$v" own > "$OUT/ce-$v.own.txt" 2>&1 || status=1
    head -n 20 "$OUT/ce-$v.own.txt"
done
wait
echo "-- the Windows CE reader's suites on SCI3 --"
for name in reader reader-pvr reader-pvr-read boot generic generic-pvr-read fast fast-pvr-read film; do
    if [ "$(cat "$OUT/$name.status")" = ok ]; then echo "PASS  $name: $(tail -n 1 "$OUT/$name.txt")"
    else echo "FAIL  $name: $(tail -n 3 "$OUT/$name.txt" | cut -c1-300)"; status=1; fi
done
echo "-- the generic module's reader on both drivers --"
if cmp "$OUT/loader-old.txt" "$OUT/loader-new.txt" && grep -q ' requests in ' "$OUT/loader-new.txt"; then
    echo "PASS  the same results: $(tail -n 1 "$OUT/loader-new.txt")"
    echo "old driver"; cat "$OUT/loader-old.err"; echo "SCI3"; cat "$OUT/loader-new.err"
else echo "FAIL  loader: $(tail -n 2 "$OUT/loader-old.err" "$OUT/loader-new.err" "$OUT/loader-new.log" 2>/dev/null | cut -c1-300)"; status=1; fi
if cmp "$OUT/loader-new.txt" "$OUT/loader-fast.txt" && grep -q ' requests in ' "$OUT/loader-fast.txt"; then
    echo "PASS  the same results with the faster check"; cat "$OUT/loader-fast.err"
else echo "FAIL  loader-fast: $(tail -n 2 "$OUT/loader-fast.err" "$OUT/loader-fast.log" 2>/dev/null | cut -c1-300)"; status=1; fi
echo "-- the music by runs --"
# shellcheck disable=SC2086
if $CC $WARN $SAN $READER -DKUI_SCI3=1 -DSCI3_HOST=1 -DSCI3_HOST_REGION=1 -DKUI_ARMADA_CE_EXCERPT=1 \
    -DKUI_ARMADA_CE_STREAM=1 -DKUI_ARMADA_CE_STREAM_RUNS=1 -DKUI_ARMADA_CE_STREAM_EMERGENCY_PIO=1 \
    -DKUI_ARMADA_CE_STREAM_CHAIN=1 -DKUI_ARMADA_CE_STREAM_TRANSPORT_TEST=1 $INC "$SCI3" \
    src/loader/armada_ce_stream_transport.c src/core/retail_cursor.c src/core/retail_image.c \
    tests/test_wince_music_runs.c -o "$OUT/runs" &&
    "$OUT/runs" "${SCI3_CE_RUN_SEEDS:-600}" > "$OUT/runs.txt" 2>&1; then sed 's/^/PASS  /' "$OUT/runs.txt"
else echo "FAIL  runs: $(tail -n 3 "$OUT/runs.txt" 2>/dev/null | cut -c1-300)"; status=1; fi
exit $status
