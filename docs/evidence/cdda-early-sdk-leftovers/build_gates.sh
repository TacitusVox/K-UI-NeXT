#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Builds gates.c against TREE with each core source compiled with its own production switches from the K-UI
# build's make log (as real_route_prod.sh does), plus vmu_native_heap.o's switches for gates.c itself.
# usage: build_gates.sh TREE MAKELOG OUT
set -e
TREE=$(readlink -f "$1"); ML=$(readlink -f "$2"); OUT=$(readlink -f "$3"); H=$(cd "$(dirname "$0")" && pwd)
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
flags() { grep -E " $1( |$)" "$ML" | head -1 | tr ' ' '\n' | grep -E '^-D' | grep -v -e KUI_BUILD_ID -e CDDA_MANIFEST | tr '\n' ' '; }
SRC="src/core/vmu_native_program.c src/core/vmu_native_cache_seed.c src/core/vmu_native_resolution_cache.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c src/core/native_scan_index.c src/core/hash.c src/core/data.c"
cd "$TREE"; objs=""
for f in $SRC; do o="$W/$(basename "$f" .c).o"; F=$(flags "$f"); cc -std=c11 -O1 -w -fno-pie -c $F -I include "$f" -o "$o"; objs="$objs $o"; done
F=$(flags src/core/vmu_native_heap.c)
cc -std=c11 -O1 -w -fno-pie -no-pie $F -I include "$H/gates.c" $objs -o "$OUT"
