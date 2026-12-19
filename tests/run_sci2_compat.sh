#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The original SCI microSD calls served by SCI2, against a simulated card.
# Host only. No Dreamcast program links the layer yet.
set -eu
cd "$(dirname "$0")/.."
build=$(mktemp -d "${TMPDIR:-/tmp}/kui-sci2-compat.XXXXXXXX")
trap 'rm -rf "$build"' EXIT
export ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0}
export UBSAN_OPTIONS=${UBSAN_OPTIONS:-halt_on_error=1}
${CC:-cc} -std=c11 -O1 -g -Wall -Wextra -Werror -Wpedantic \
    -fsanitize=address,undefined -fno-omit-frame-pointer \
    -DKUI_SCI2_COMPAT_TEST=1 -Iinclude -Isrc/experimental/sci2 \
    tests/test_sci2_compat.c src/experimental/sci2/compat.c \
    src/experimental/sci2/card.c src/experimental/sci2/reader.c -o "$build/compat"
"$build/compat"
