#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Run from the source root. Pass the private corpus containing games/.
set -euo pipefail
root=${1:?path to the startup corpus}
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
flags=(-std=c11 -O2 -Wall -Wextra -Werror -ffunction-sections -fdata-sections -Wl,--gc-sections
    -Iinclude -Isrc/core -DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1
    -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_HEAP_V201_ALLOWED=1
    -DKUI_NATIVE_SCAN_INDEX=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_DATA_WORD_PROOF=1
    -DKUI_NATIVE_VPOINT=1 -DKUI_NATIVE_VPOINT_ALLOWED=1)
"${CC:-cc}" "${flags[@]}" tests/test_vmu_native_vpoint.c \
    src/core/vmu_native_{program,cache_seed,resolution_cache,discovery,layout,heap,exit,patch}.c \
    src/core/{native_sdk_sci_family,native_scan_index,hash,data}.c -o "$out/test"
"$out/test" "$root"/games/{1395-,1396-}*/1ST_READ.BIN
