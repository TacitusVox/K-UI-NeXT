#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
set -euo pipefail
cd "${1:-$(dirname "$(realpath "$0")")/small}"
rev=$(git rev-parse --short=12 HEAD)
out=${2:-build/exp}
test ! -e "$out"
test -z "$(git status --porcelain)"
export REPO="$PWD" PATH="$PWD/.deps/sh-elf/bin:$PATH" PYTHONDONTWRITEBYTECODE=1
MAKEFLAGS="-j${JOBS:-3}" bash docs/evidence/cdda-stream-ports-round-1/build.sh "$out" "$rev" \
 TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 \
 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1 \
 TOY_ZERO_TAIL_CACHED=1 TOY_ROUTE_BIND_CACHED=1 TOY_EARLY_P2_FORM3=1 TOY_DIRECT_TAIL=1 TOY_CART_LEASE=1 TOY_EXP_LEASE=1
python3 tools/check_native_test_vga.py "$out"
python3 tools/runtime_package.py verify "$out/retail-toy-test-105.kui"
sha256sum "$out/retail-toy-test-105.kui"
