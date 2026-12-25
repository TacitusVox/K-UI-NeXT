#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Deep Fighter RET study: rebuild the RAM-map standalone reader
# 51494846b661 from its commit in a scratch worktree, check that it is the
# delivered module byte for byte, and list which of its code can show the
# page titled RET (reader_ret_sites.py). Host only; nothing is delivered.
#
# usage: sh reader_check.sh <scratch dir> <out file>
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/../../.." && pwd)
T=$1
OUT=$2
COMMIT=51494846b661bc776be3aea15eeb65718a85995c
WT="$T/wt"
mkdir -p "$T"
if [ ! -d "$WT" ]; then
    git -C "$REPO" worktree add --detach "$WT" "$COMMIT" >/dev/null
fi
test "$(git -C "$WT" rev-parse HEAD)" = "$COMMIT"
ln -sfn "$REPO/.deps" "$WT/.deps"
(cd "$WT" && PATH="$REPO/.deps/sh-elf/bin:$PATH" \
    make -B -f Makefile.native-standalone-ram-map-low BUILD_ID=51494846b661 BUILD=build/low \
    build/low/retail-native-standalone.kui >"$T/build-low.log" 2>&1)
DELIVERED="$REPO/docs/evidence/cdda-speed-devils-ram-map/retail-native-standalone-51494846b661.kui"
{
    echo "commit $COMMIT, recipe Makefile.native-standalone-ram-map-low, BUILD_ID 51494846b661"
    echo "toolchain: $("$REPO/.deps/sh-elf/bin/sh-elf-gcc" --version | head -1)"
    echo "switches of the resident (from the make log):"
    grep -m1 'src/loader/retail_resident.c' "$T/build-low.log" | tr ' ' '\n' | grep '^-DKUI_' | sed 's/^/    /'
    a=$(sha256sum "$WT/build/low/retail-native-standalone.kui" | cut -d' ' -f1)
    b=$(sha256sum "$DELIVERED" | cut -d' ' -f1)
    echo "rebuilt module SHA-256   $a"
    echo "delivered module SHA-256 $b"
    if [ "$a" = "$b" ]; then echo "rebuilt = delivered: yes"; else echo "rebuilt = delivered: NO"; fi
    python3 -I "$HERE/reader_ret_sites.py" "$WT/build/low/resident-sci.elf" \
        "$REPO/.deps/sh-elf/bin/sh-elf-objdump" "$WT/build/low/resident-sci.bin" "$DELIVERED"
} >"$OUT"
cat "$OUT"
