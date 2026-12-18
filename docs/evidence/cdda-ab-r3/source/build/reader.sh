#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
set -eo pipefail
here=$(cd "$(dirname "$0")" && pwd)
kit=${1:?kit A or B}
case "$kit" in
 A) extra=(TOY_VIVA_START=1 TOY_DIRECT_TAIL=1);;
 B) extra=(TOY_EXIT_J=1);;
 *) exit 2;;
esac
cd "${2:?clean checkout of the reader source}"
test -z "$(git status --porcelain)"
rev=$(git rev-parse --short=12 HEAD)
case "$kit-$rev" in
 A-1523735084fd|A-88627460d1de|B-65376f42d237) out="build/fix-$rev";;
 A-2addc58517a9) rev=592990d24355; out=build/original-A;;
 B-654c339fd1c2) rev=24cd3c22df29; out=build/original-B;;
 *) exit 2;;
esac
[[ "$rev" =~ ^[0-9a-f]{12}$ ]]
test ! -e "$out" || { echo "Build directory already exists $out"; exit 2; }
export REPO="$PWD" PATH="$PWD/.deps/sh-elf/bin:$PATH" PYTHONDONTWRITEBYTECODE=1
MAKEFLAGS="-j${JOBS:-3}" bash docs/evidence/cdda-stream-ports-round-1/build.sh "$out" "$rev" \
 TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 \
 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1 \
 TOY_ZERO_TAIL_CACHED=1 TOY_ROUTE_BIND_CACHED=1 TOY_EARLY_P2_FORM3=1 "${extra[@]}"
python3 tools/check_native_test_vga.py "$out"
python3 tools/runtime_package.py verify "$out/retail-toy-test-105.kui"
sha256sum "$out/retail-toy-test-105.kui"
echo "PASS $kit $rev $out"
