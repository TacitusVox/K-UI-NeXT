#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-2 round 1 (host only): build row.c (5.6 check 1) from the production src/core/native_direct_start.c into
# OUT (a scratch folder; never the repository). Check 4's tools (g3_prod, g3_rows, admits, stage_replay) are
# built from the production sources by docs/evidence/cdda-f1-round-1/build.sh.
# Run from the repository root. usage: bash .../build.sh OUT
set -e
O=${1:?usage: build.sh OUT}; mkdir -p $O
cc -std=c11 -O2 -Wall -Werror -I include -I src/core docs/evidence/cdda-f2-round-1/row.c src/core/hash.c \
  src/core/retail_image.c src/core/game_metadata.c src/core/japanese_text.c src/core/data.c -o $O/row
echo built: $(ls $O | tr '\n' ' ')
