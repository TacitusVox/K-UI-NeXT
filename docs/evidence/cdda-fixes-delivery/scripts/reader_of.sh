#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# reader_of.c for one tree, with the switches of K-UI's games_retail.o. usage: reader_of.sh TREE MAKELOG OUT
set -e
H=$(cd "$(dirname "$0")" && pwd); L=$(readlink -f "$2"); O=$(readlink -m "$3"); cd "$1"
F=$(grep -E " src/apps/games_retail.c( |$)" "$L" | head -1 | tr ' ' '\n' | grep '^-DKUI' | grep -v -e MANIFEST -e BUILD_ID | tr '\n' ' ')
X=; [ ! -f src/core/native_short_start.c ] || X="-DSHORT src/core/native_short_start.c"
cc -std=c11 -O1 -w $F -I include -I src/apps "$H/reader_of.c" src/core/game_metadata.c src/core/native_direct_start.c $X src/core/japanese_text.c src/core/hash.c src/core/data.c -o "$O"
