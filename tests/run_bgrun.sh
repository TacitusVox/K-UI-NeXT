#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Host check of the run reader's driver half (docs/background-run-spec.md 6).
# A host test on a model, not a console result.
#   tests/run_bgrun.sh [output directory] [sci3.c] [quick]
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/.." && pwd)
OUT=${1:-$REPO/build/bgrun-host}
SCI3=${2:-$REPO/src/experimental/sci3/sci3.c}
CC=${HOST_CC:-cc}
mkdir -p "$OUT"
for mode in "address,undefined" "undefined"; do
    "$CC" -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=$mode -fno-sanitize-recover=undefined \
        -DSCI3_HOST -DSCI3_HOST_STREAM -DKUI_SCI3=1 -DKUI_BG_RUN=1 \
        -I"$REPO/include" -I"$REPO/src/loader" "$HERE/test_bgrun.c" "$SCI3" -o "$OUT/test_bgrun"
    echo "== sanitizers: $mode"
    "$OUT/test_bgrun" ${3:-}
done
# SCI3's own stream checks with the run sketch compiled in: the shared start,
# arming and end of a reception must leave every transcript as SCI3 has it.
FLAGS="-std=c11 -O1 -g -Wall -Wextra -Werror -Wpedantic -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer"
INC="-I$REPO/include -I$REPO/src/loader"
OLD_STREAM="-DOLD_DRIVER -DKUI_RETAIL_ASYNC_TEST=1 -DKUI_RETAIL_ASYNC=1 -DKUI_RETAIL_GD_ASYNC=1 \
 -DKUI_RETAIL_TRANSPORT=1 -DKUI_SCI_SD_NO_BLOCK=1 -DKUI_GENERAL_SCI_RESUME_FIX=1 \
 -DKUI_RETAIL_NATIVE_DISC_CHECK=1 -DKUI_RETAIL_NATIVE_DRIVE_STATE=1 -DKUI_SCI_STREAM_TEST=1 -DKUI_SCI_SD_TEST=1"
# shellcheck disable=SC2086
"$CC" $FLAGS $OLD_STREAM $INC "$REPO/src/loader/sci_stream.c" "$REPO/src/loader/sci_sd_bus.c" "$HERE/test_sci3_stream.c" -o "$OUT/stream-old"
# shellcheck disable=SC2086
"$CC" $FLAGS -DSCI3_HOST -DSCI3_HOST_STREAM -DKUI_BG_RUN=1 $INC "$SCI3" "$HERE/test_sci3_stream.c" "$HERE/bgrun_sci3_stubs.c" -o "$OUT/stream-run"
"$OUT/stream-old" same | grep -v '\[by design\]' > "$OUT/old.cmp"
"$OUT/stream-run" same | grep -v '\[by design\]' > "$OUT/run.cmp"
if cmp -s "$OUT/old.cmp" "$OUT/run.cmp"; then
    echo "SAME  SCI3 with runs compiled in = the delivered stream: $(grep -c '^==' "$OUT/run.cmp") scenarios, $(wc -l < "$OUT/run.cmp") lines"
else
    echo "DIFF  SCI3 with runs compiled in:"; diff "$OUT/old.cmp" "$OUT/run.cmp" | head -20; exit 1
fi
if "$OUT/stream-run" own > "$OUT/run.own.txt" 2>&1; then echo "PASS  SCI3's own stream checks with runs compiled in"
else grep -v '^ok ' "$OUT/run.own.txt" | head -5; echo "FAIL  SCI3's own stream checks with runs compiled in"; exit 1; fi
