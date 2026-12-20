#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The SCI4 sketch on the host model (a host test, not a console result):
# the delivered block reader, SCI3 and SCI4 through the same scenarios of
# tests/test_sci3_block.c, then SCI3's and SCI4's own checks.
#   docs/evidence/sci4-spec/host.sh [output directory] [sci3.c]
# Run with docs/evidence/sci4-spec/sketch.patch applied.
set -u
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
OUT=${1:-$REPO/build/sci4-sketch-host}; SRC=${2:-$REPO/src/experimental/sci3/sci3.c}
mkdir -p "$OUT"; cd "$REPO"
FLAGS="-std=c11 -O1 -g -Wall -Wextra -Werror -Wpedantic -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer"
INC="-Iinclude -Isrc/loader"
OLD_PACED="-DOLD_DRIVER -DKUI_SCI_SD_TEST=1 -DKUI_RETAIL_TRANSPORT=1 -DKUI_RETAIL_LOW_RESIDENT=1 -DKUI_RETAIL_FAST_IO=1 -DKUI_NATIVE_VMU_ONLY=1 -DKUI_NATIVE_VMU_LITE=1 -DKUI_VMU_NATIVE_PERSISTENT_PROBE=1 -DKUI_NATIVE_VMU_SCI_RX_PACED=1 -DKUI_SCI_SD_PIO_ONLY=0 -DPACED_CHECK -DLOAN_CHECK"
NEW_PACED="-DSCI3_HOST -DKUI_VMU_NATIVE_PERSISTENT_PROBE=1 -DKUI_NATIVE_VMU_SCI_RX_PACED=1 -DPACED_CHECK -DLOAN_CHECK"
# shellcheck disable=SC2086
{
cc $FLAGS $OLD_PACED $INC src/loader/sd_reader.c src/loader/retail_sd.c src/loader/sci_sd_bus.c tests/test_sci3_block.c -o "$OUT/block-old-vmu"
cc $FLAGS $NEW_PACED $INC "$SRC" tests/test_sci3_block.c -o "$OUT/block-new-vmu"
cc $FLAGS $NEW_PACED -DKUI_SCI4=1 $INC "$SRC" tests/test_sci3_block.c -o "$OUT/block-new4-vmu"
cc $FLAGS $NEW_PACED -DKUI_SCI4=1 -DKUI_SCI3_RETRY=1 $INC "$SRC" tests/test_sci3_block.c -o "$OUT/block-new4-vmu-retry"
} 2>&1 | grep 'error:' | head -5
status=0
for v in block-old-vmu block-new-vmu block-new4-vmu; do
    "$OUT/$v" same > "$OUT/$v.same.txt" 2> "$OUT/$v.same.err" || { echo "STOP $v: $(tail -n 1 "$OUT/$v.same.err" | cut -c1-200)"; status=1; }
    grep -v '\[by design\]' "$OUT/$v.same.txt" > "$OUT/$v.cmp"
done
for v in block-new-vmu block-new4-vmu; do
    d=$(diff "$OUT/block-old-vmu.cmp" "$OUT/$v.cmp" | grep -c '^[<>]')
    echo "delivered driver against $v: $d differing lines of $(wc -l < "$OUT/$v.cmp") in $(grep -c '^==' "$OUT/$v.cmp") scenarios"
    [ "$d" -eq 0 ] || status=1
done
d=$(diff "$OUT/block-new-vmu.same.txt" "$OUT/block-new4-vmu.same.txt" | grep -c '^[<>]')
echo "SCI3 against SCI4, lines marked by design included: $d differing lines"
for v in block-new-vmu block-new4-vmu block-new4-vmu-retry; do
    if "$OUT/$v" own > "$OUT/$v.own.txt" 2>&1; then echo "PASS $v own checks: $(tail -n 1 "$OUT/$v.own.txt")"
    else echo "FAIL $v own checks: $(tail -n 1 "$OUT/$v.own.txt" | cut -c1-120)"; status=1; fi
done
grep '^ok \|^     ' "$OUT/block-new4-vmu.own.txt" | sed 's/^/    /'
exit $status
