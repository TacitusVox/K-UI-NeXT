#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Virtua Cop 2's music on the card model: sh tests/run_vc2_music.sh OUT [GAMES]
set -eu
OUT=${1:?"an output directory"}
mkdir -p "$OUT"
${HOST_CC:-cc} -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
    -DKUI_VC2_MUSIC_HOST_TEST=1 -DSCI3_HOST=1 -DSCI3_HOST_REGION=1 -DKUI_RETAIL_ASYNC=1 -DKUI_RETAIL_CE=1 -DKUI_SCI3=1 \
    -DKUI_CE_SCI_SLOW_AFTER_OVERRUN=1 -DKUI_CE_SCI_FAST_TAKE=1 -DKUI_ARMADA_CE_STREAM_RUNS=1 \
    -Isrc/loader/vc2_music -Iinclude -Isrc/loader -Itests \
    src/experimental/sci3/sci3.c src/loader/vc2_music/vc2_music.c tests/test_vc2_music.c -o "$OUT/vc2-music"
ASAN_OPTIONS=detect_leaks=0 "$OUT/vc2-music" "${2:-60}"
