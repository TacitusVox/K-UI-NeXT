#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Host check of SCI3 against the delivered drivers. A host test on a model,
# not a console result.
#
#   tests/run_sci3.sh [output directory] [sci3.c]
#
# Builds SCI3 (src/experimental/sci3/sci3.c unless another copy is named), its
# SCI4 switch in the Standard readers' two captures, and
# the delivered stream engine, bus and block reader from this tree on one
# model (tests/sci3_model.h), runs the same scenarios through both, and
# compares the transcripts. Lines marked "[by design]" are the differences
# listed in docs/sci3-spec.md section 10; every other line must be
# identical. Then runs SCI3's own checks in each build. Exits non-zero on
# any difference, failed check or model stop.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/.." && pwd)
OUT=${1:-$REPO/build/sci3-host}
SCI3=${2:-$REPO/src/experimental/sci3/sci3.c}
CC=${HOST_CC:-cc}
FLAGS="-std=c11 -O1 -g -Wall -Wextra -Werror -Wpedantic -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer"
INC="-I$REPO/include -I$REPO/src/loader"
mkdir -p "$OUT"
status=0

# The flags the Background readers compile the delivered files with.
OLD_STREAM="-DOLD_DRIVER -DKUI_RETAIL_ASYNC_TEST=1 -DKUI_RETAIL_ASYNC=1 -DKUI_RETAIL_GD_ASYNC=1 \
 -DKUI_RETAIL_TRANSPORT=1 -DKUI_SCI_SD_NO_BLOCK=1 -DKUI_GENERAL_SCI_RESUME_FIX=1 \
 -DKUI_RETAIL_NATIVE_DISC_CHECK=1 -DKUI_RETAIL_NATIVE_DRIVE_STATE=1 -DKUI_SCI_STREAM_TEST=1 -DKUI_SCI_SD_TEST=1"
OLD_LOAN="-DKUI_VMU_NATIVE_BACKGROUND=1 -DKUI_VMU_NATIVE_PERSISTENT_PROBE=1 -DLOAN_CHECK"
NEW_STREAM="-DSCI3_HOST -DSCI3_HOST_STREAM"
NEW_LOAN="-DKUI_VMU_NATIVE_PERSISTENT_PROBE=1 -DLOAN_CHECK"

build() { # name, flags, sources...
    name=$1; flags=$2; shift 2
    # shellcheck disable=SC2086
    $CC $FLAGS $flags $INC "$@" -o "$OUT/$name"
}
same() { # old, new[, a field an option keeps its own word in]: transcripts equal
           # but for the lines marked by design
    "$OUT/$1" same > "$OUT/$1.same.txt"
    if ! "$OUT/$2" same > "$OUT/$2.same.txt" 2> "$OUT/$2.same.err"; then
        echo "STOP  $2: $(tail -n 1 "$OUT/$2.same.err" | cut -c1-200)"
        status=1
        return
    fi
    rm -f "$OUT/$2.same.err"
    grep -v '\[by design\]' "$OUT/$1.same.txt" | sed "s/ ${3:-none}=[0-9,]*//" > "$OUT/$1.same.cmp"
    grep -v '\[by design\]' "$OUT/$2.same.txt" | sed "s/ ${3:-none}=[0-9,]*//" > "$OUT/$2.same.cmp"
    lines=$(wc -l < "$OUT/$2.same.cmp")
    scenarios=$(grep -c '^==' "$OUT/$2.same.cmp")
    if cmp -s "$OUT/$1.same.cmp" "$OUT/$2.same.cmp"; then
        echo "SAME  $2 = $1: $scenarios scenarios, $lines transcript lines identical"
        grep '\[by design\]' "$OUT/$1.same.txt" > "$OUT/$1.design.cmp" || true
        grep '\[by design\]' "$OUT/$2.same.txt" > "$OUT/$2.design.cmp" || true
        differing=$(diff "$OUT/$1.design.cmp" "$OUT/$2.design.cmp" | grep -c '^>' || true)
        echo "      lines marked as differing by design: $(wc -l < "$OUT/$2.design.cmp"), of which $differing differ"
        rm -f "$OUT/$1.design.cmp" "$OUT/$2.design.cmp"
    else
        echo "DIFF  $2 against $1:"
        diff "$OUT/$1.same.cmp" "$OUT/$2.same.cmp" | head -40
        status=1
    fi
    rm -f "$OUT/$1.same.cmp" "$OUT/$2.same.cmp"
}
own() { # new
    if "$OUT/$1" own > "$OUT/$1.own.txt" 2>&1; then
        sed "s/^/      /" "$OUT/$1.own.txt"
        echo "PASS  $1 own checks"
    else
        grep -v '^ok \|^   ' "$OUT/$1.own.txt" | head -n 3 | cut -c1-200
        echo "FAIL  $1 own checks ($(grep -c '^FAIL' "$OUT/$1.own.txt") failed lines)"
        status=1
    fi
}

echo "-- stream profile (Background readers) --"
build stream-old "$OLD_STREAM" "$REPO/src/loader/sci_stream.c" "$REPO/src/loader/sci_sd_bus.c" "$HERE/test_sci3_stream.c"
build stream-old-loan "$OLD_STREAM $OLD_LOAN" "$REPO/src/loader/sci_stream.c" "$REPO/src/loader/sci_sd_bus.c" "$HERE/test_sci3_stream.c"
build stream-new "$NEW_STREAM" "$SCI3" "$HERE/test_sci3_stream.c"
build stream-new-loan "$NEW_STREAM $NEW_LOAN" "$SCI3" "$HERE/test_sci3_stream.c"
build stream-new-slice "$NEW_STREAM -DKUI_SCI3_SLICE=1" "$SCI3" "$HERE/test_sci3_stream.c"
build stream-new-loan-slice "$NEW_STREAM $NEW_LOAN -DKUI_SCI3_SLICE=1" "$SCI3" "$HERE/test_sci3_stream.c"
build stream-new-revive "$NEW_STREAM -DKUI_SCI3_REVIVE=1" "$SCI3" "$HERE/test_sci3_stream.c"
build stream-new-slice-revive "$NEW_STREAM -DKUI_SCI3_SLICE=1 -DKUI_SCI3_REVIVE=1" "$SCI3" "$HERE/test_sci3_stream.c"
same stream-old stream-new
same stream-old-loan stream-new-loan
same stream-old stream-new-slice
same stream-old-loan stream-new-loan-slice
# Revival counts its tries in the byte the delivered engine calls unrepaired.
same stream-old stream-new-revive unrepaired
same stream-old stream-new-slice-revive unrepaired
for v in stream-new stream-new-loan stream-new-slice stream-new-loan-slice stream-new-revive stream-new-slice-revive; do own $v; done

echo "-- block profile (Standard readers) --"
# The flags the Standard readers compile the delivered files with: Virtual
# VMU On (paced capture, lends its port) and Virtual VMU Off (unpaced, no loan).
OLD_PACED="-DOLD_DRIVER -DKUI_SCI_SD_TEST=1 -DKUI_RETAIL_TRANSPORT=1 -DKUI_RETAIL_LOW_RESIDENT=1 \
 -DKUI_RETAIL_FAST_IO=1 -DKUI_NATIVE_VMU_ONLY=1 -DKUI_NATIVE_VMU_LITE=1 -DKUI_VMU_NATIVE_PERSISTENT_PROBE=1 \
 -DKUI_NATIVE_VMU_SCI_RX_PACED=1 -DKUI_SCI_SD_PIO_ONLY=0 -DPACED_CHECK -DLOAN_CHECK"
OLD_PLAIN="-DOLD_DRIVER -DKUI_SCI_SD_TEST=1 -DKUI_RETAIL_TRANSPORT=1 -DKUI_RETAIL_LOW_RESIDENT=1 \
 -DKUI_RETAIL_FAST_IO=1 -DKUI_RETAIL_NATIVE_DISC_CHECK=1 -DKUI_RETAIL_NATIVE_DRIVE_STATE=1"
OLD_BLOCK="$REPO/src/loader/sd_reader.c $REPO/src/loader/retail_sd.c $REPO/src/loader/sci_sd_bus.c"
NEW_PACED="-DSCI3_HOST -DKUI_VMU_NATIVE_PERSISTENT_PROBE=1 -DKUI_NATIVE_VMU_SCI_RX_PACED=1 -DPACED_CHECK -DLOAN_CHECK"
NEW_PLAIN="-DSCI3_HOST"
# shellcheck disable=SC2086
build block-old-vmu "$OLD_PACED" $OLD_BLOCK "$HERE/test_sci3_block.c"
# shellcheck disable=SC2086
build block-old-off "$OLD_PLAIN" $OLD_BLOCK "$HERE/test_sci3_block.c"
build block-new-vmu "$NEW_PACED" "$SCI3" "$HERE/test_sci3_block.c"
build block-new-off "$NEW_PLAIN" "$SCI3" "$HERE/test_sci3_block.c"
build block-new-vmu-retry "$NEW_PACED -DKUI_SCI3_RETRY=1" "$SCI3" "$HERE/test_sci3_block.c"
build block-new-off-retry "$NEW_PLAIN -DKUI_SCI3_RETRY=1" "$SCI3" "$HERE/test_sci3_block.c"
# SCI4 (docs/sci4-spec.md, docs/sci4-off-spec.md): the speed step of the
# paced capture and of the unpaced one.
build block-sci4-vmu "$NEW_PACED -DKUI_SCI4=1" "$SCI3" "$HERE/test_sci3_block.c"
build block-sci4-vmu-retry "$NEW_PACED -DKUI_SCI4=1 -DKUI_SCI3_RETRY=1" "$SCI3" "$HERE/test_sci3_block.c"
build block-sci4-off "$NEW_PLAIN -DKUI_SCI4=1" "$SCI3" "$HERE/test_sci3_block.c"
build block-sci4-off-retry "$NEW_PLAIN -DKUI_SCI4=1 -DKUI_SCI3_RETRY=1" "$SCI3" "$HERE/test_sci3_block.c"
same block-old-vmu block-new-vmu
same block-old-off block-new-off
same block-old-vmu block-sci4-vmu
same block-old-off block-sci4-off
for v in block-new-vmu block-new-off block-new-vmu-retry block-new-off-retry block-sci4-vmu block-sci4-vmu-retry \
    block-sci4-off block-sci4-off-retry; do own $v; done
exit $status
