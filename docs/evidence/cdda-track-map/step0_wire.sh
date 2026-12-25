#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The track map over 80 tracks (docs/cdda-track-map-spec.md), step 0 part 2: step0_wire.c built against
# TREE's src/core/retail_image.c with K-UI's flags (Makefile.dc: the extended map and the capacity
# encoder) and with the CD music reader stage's map flags, without and with the wide switch.
# TREE is a tree with the prototype (prototype.diff) applied. Host only; no game file is read.
# EXTRAS: the extra pieces to try (default 0 17 57 58 for 255 slots; the 240-slot run used 0 42 43 57).
# usage: step0_wire.sh TREE OUT_DIR
set -e
H=$(cd "$(dirname "$0")" && pwd); T=$(readlink -f "${1:?tree}"); O=$(readlink -f "${2:?out}")
WP=$(mktemp -d); trap 'rm -rf "${WP:?}"' EXIT
SRC="$T/src/core/retail_image.c $T/src/core/hash.c $T/src/core/data.c"
CF="-std=c11 -O1 -w -I $T/include"
READER="-DKUI_NATIVE_BACKGROUND_COMPACT=1 -DKUI_NATIVE_DUAL_READERS=1 -DKUI_NATIVE_BACKGROUND_MAP160=1"
cc $CF -DSTEP0_ENCODE -DKUI_RETAIL_EXTENDED_MAP=1 -DKUI_RETAIL_MANIFEST_CAPACITY=1 "$H/step0_wire.c" $SRC -o "$WP/enc"
cc $CF $READER "$H/step0_wire.c" $SRC -o "$WP/dec160"
cc $CF $READER -DKUI_NATIVE_BACKGROUND_MAP_WIDE=1 "$H/step0_wire.c" $SRC -o "$WP/decwide"
{
  echo "tree: commit $(git -C "$T" rev-parse --short=12 HEAD), with $(git -C "$T" diff --stat | tail -1)"
  for extra in ${EXTRAS:-0 17 57 58}; do
    echo "== one extent per track file + $extra pieces"
    rc=0; "$WP/enc" "$extra" "$WP/wire.bin" || rc=$?
    if [ "$rc" = 0 ]; then
      printf 'standard reader stage (160): '; "$WP/dec160" "$WP/wire.bin"
      printf 'wide reader stage:           '; "$WP/decwide" "$WP/wire.bin"
    else
      echo "(no wide wire written: encode result above)"
    fi
  done
} > "$O/step0-wire.txt" 2>&1
cat "$O/step0-wire.txt"
