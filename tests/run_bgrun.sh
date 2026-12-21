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
