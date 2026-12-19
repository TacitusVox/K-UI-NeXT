#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Invoke this from the clean reader checkout, with one kit letter.
set -euo pipefail
here=$(dirname "$(realpath "$0")")
kit=${1:?Give a single kit letter A to L}
case "$kit" in
 A) extra=(TOY_VIVA_START=1 TOY_DIRECT_TAIL=1);;
 B) extra=(TOY_EXIT_J=1);;
 C) extra=(TOY_LAKE13=1);;
 D) extra=(TOY_LONG_MAP=1);;
 E) extra=(TOY_GD_SOUND_READ=1 TOY_HYDRO_SOUND=1);;
 F) extra=(TOY_VPOINT=1);;
 G) extra=(TOY_BURRRN=1);;
 H) extra=(TOY_V8J=1);;
 I) extra=(TOY_F3_TAILS=1);;
 J) extra=(TOY_AIRFORCE=1);;
 K) extra=(TOY_GD_SOUND_READ=1 TOY_HYDRO_US=1);;
 L) extra=(TOY_REDLINE=1);;
 *) exit 2;;
esac
rev=$(awk -F '\t' -v k="$kit" '$1==k {print $3}' "$here/BUILDS.tsv")
digest=$(awk -F '\t' -v k="$kit" '$1==k {print $3}' "$here/MODULES.tsv")
test "$(git rev-parse HEAD)" = "$rev"
test -z "$(git status --porcelain)"
out="build/morning-$kit"
test ! -e "$out"
export REPO="$PWD" PATH="$PWD/.deps/sh-elf/bin:$PATH" PYTHONDONTWRITEBYTECODE=1
MAKEFLAGS="-j${JOBS:-2}" bash docs/evidence/cdda-stream-ports-round-1/build.sh "$out" "${rev:0:12}" \
 TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 \
 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1 \
 TOY_ZERO_TAIL_CACHED=1 TOY_ROUTE_BIND_CACHED=1 TOY_EARLY_P2_FORM3=1 "${extra[@]}"
python3 tools/check_native_test_vga.py "$out"
python3 tools/runtime_package.py verify "$out/retail-toy-test-105.kui"
printf '%s  %s\n' "$digest" "$out/retail-toy-test-105.kui" |sha256sum -c -
echo "PASS $kit $rev $digest"
