#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Build the reader of docs/wince-surfer-own-player.md: Surfer 3's source, from-surfer3.patch, and the shorter slow spell.
#   REPO  a checkout of 5b96ac29 with the Surfer 3 kit's reader.patch applied (the tree of ab548f9f) and then
#         from-surfer3.patch, all staged; FatFs prepared
#   OUT   a new folder; KallistiOS's environ.sh is sourced already
set -euo pipefail
: "${REPO:?}" "${OUT:?}"
export PYTHONDONTWRITEBYTECODE=1
E=$(cd "$(dirname "$0")" && pwd)
WINDOW="KUI_CE_SLOW_WINDOW=2 KUI_CE_SLOW_ADAPT=3"
cd "$REPO"
test "$(git rev-parse HEAD)" = 5b96ac29cf6fa42bd85161de2177ce62fe5c680b
git diff --quiet
git -c core.abbrev=8 diff --cached ab548f9f | cmp - "$E/from-surfer3.patch"
id=$({ git -c core.abbrev=8 diff --binary --cached HEAD; echo "$WINDOW"; } | sha256sum | cut -c1-12)
dir=build/wwp-ce-stream-championship-surfer-sci3-runs-report-quartz-256
mkdir "$OUT"
make -B -j3 -f Makefile.wwp-stream "$dir/entry.elf" BUILD_ID="$id" KUI_WINCE_CDDA_WWP_KERNEL=CHAMPIONSHIP_SURFER KUI_CE_SCI3=1 \
    KUI_CE_CDDA_RUNS=1 KUI_CE_CDDA_VRAM_DMA=1 KUI_CE_CDDA_VRAM_READ=1 KUI_CE_REPORT_SAVE=1 KUI_CE_CDDA_QUARTZ=1 \
    KUI_CE_CDDA_COMPACT=1 KUI_CE_SFD_PROOF=1 $WINDOW >"$OUT/build.log" 2>&1
python3 -B tools/runtime_package.py build "$dir/entry.elf" "$OUT/own.kui" --build-id "$id" >>"$OUT/build.log"
cp -r "$dir" "$OUT/own"; cp "$OUT/own.kui" "$OUT/own/test.kui"
sha256sum "$OUT/own.kui"; echo "build ID $id"
