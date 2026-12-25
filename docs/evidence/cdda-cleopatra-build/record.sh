#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# K-UI's record of a program for launch_path.sh, each source built with the switches K-UI's make line gives it.
# usage, from the tree: record.sh MAKELOG PROGRAM WIRE DIGEST [FLAGS]
#   MAKELOG: K-UI's make -n output. FLAGS: 7D0027FF, the pd 2.02 route's; 7C0027FF is the same without that route.
set -e
H=$(cd "$(dirname "$0")" && pwd); ML=$1; P=$2; T=$(mktemp -d); trap 'rm -rf "${T:?}"' EXIT
flags() { grep -E " src/core/$1\.c( |$)" "$ML" | head -1 | tr ' ' '\n' | grep -E '^-DKUI_' | grep -v KUI_BUILD_ID | tr '\n' ' '; }
objs=
for s in vmu_native_{program,cache_seed,discovery,layout,heap,exit,patch,discovery_pd109,discovery_pd107,discovery_pd202,resolution_cache,stage_placement} \
  native_sdk_sci_family native_scan_index hash data; do
  F=$(flags $s); [ -n "$F" ] || { echo "no switches for $s"; exit 5; }
  cc -std=c11 -O1 -w $F -Iinclude -Isrc/core -c src/core/$s.c -o "$T/$s.o"; objs="$objs $T/$s.o"
done
cc -std=c11 -O1 $(flags vmu_native_resolution_cache) -Iinclude "$H/record.c" $objs -o "$T/record"
"$T/record" "$P" "${5:-7D0027FF}" "$3" "$4"
