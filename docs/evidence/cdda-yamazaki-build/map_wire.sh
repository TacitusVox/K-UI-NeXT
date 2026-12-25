#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Check 7: map_wire.c built from this tree's src/core/retail_image.c, the encoder with the switches of K-UI's own
# compile line and the decoder with those of the reader's stage (the standard reader's for the control). Host only.
# usage: map_wire.sh KUI_MAKELOG Y_MAKELOG STANDARD_MAKELOG READER_Y.kui
set -e
H=$(cd "$(dirname "$0")" && pwd); T=$(git -C "$H" rev-parse --show-toplevel); W=$(mktemp -d); trap 'rm -rf "${W:?}"' EXIT
sw() { # MAKELOG OBJECT_PATTERN: the KUI_ switches of the line that compiles retail_image.c into it
  sed -e ':a' -e '/\\$/N; s/\\\n//; ta' "$1" | grep -E -- "-c +src/core/retail_image\.c .*$2|-o [^ ]*$2 .*src/core/retail_image\.c" | head -1 |
    tr ' ' '\n' | grep -E '^-DKUI_(RETAIL|NATIVE|TOY|GUI|VMU)[A-Z0-9_]*=[0-9]+u?$' | grep -v FAST_CRC32 | sort -u | tr '\n' ' '; }
K=$(sw "$1" 'build/dc/src/core/retail_image\.o'); Y=$(sw "$2" 'stage/src/core/retail_image\.o'); D=$(sw "$3" 'stage/src/core/retail_image\.o')
[ -n "$K" ] && [[ $Y == *KUI_NATIVE_LONG_MAP=1* ]] && [ -n "$D" ] && [[ $D != *LONG_MAP* ]]
b() { local o=$1; shift; cc -std=c11 -O1 -g -w -fsanitize=address,undefined -fno-sanitize-recover=all "$@" -I "$T/include" "$H/map_wire.c" \
  "$T/src/core/retail_image.c" "$T/src/core/hash.c" "$T/src/core/data.c" -o "$W/$o"; }
b enc -DMAP_ENCODE $K; b y $Y; b std $D
for x in 8 26 27; do
  echo "== one piece per track and $x more"
  if "$W/enc" "$x" "$W/wire" "$4"; then
    echo "Y        $("$W/y" "$x" "$W/wire")"; echo "standard $("$W/std" "$x" "$W/wire")"
  else [ $? = 3 ]; echo "no map written"; fi
done
