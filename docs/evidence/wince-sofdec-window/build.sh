#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Build Surfer 3 again and then the same source with the shorter slow spell (docs/wince-sofdec-window-spec.md, part 2).
#   REPO  a checkout of 5b96ac29 with the kit's reader.patch applied (the tree of ab548f9f), FatFs prepared
#   KIT   the unpacked KUI-WinCE-CD256-Surfer3-Source-Checks-31DEC2026-1430-CST-a743badcc034.zip
#   OUT   a new folder; KallistiOS's environ.sh is sourced already
set -euo pipefail
: "${REPO:?}" "${KIT:?}" "${OUT:?}"
export PYTHONDONTWRITEBYTECODE=1
WINDOW="KUI_CE_SLOW_WINDOW=2 KUI_CE_SLOW_ADAPT=3"
cd "$REPO"
test "$(git rev-parse HEAD)" = 5b96ac29cf6fa42bd85161de2177ce62fe5c680b
git -c core.abbrev=8 diff --binary HEAD | cmp - "$KIT/reader.patch"
old=$(sha256sum "$KIT/reader.patch" | cut -c1-12)
new=$({ cat "$KIT/reader.patch"; echo "$WINDOW"; } | sha256sum | cut -c1-12)
test "$old" = a743badcc034
tag=CHAMPIONSHIP_SURFER
dir=build/wwp-ce-stream-championship-surfer-sci3-runs-report-quartz-256
mkdir "$OUT"
one() { # name, build ID, further settings
    make -B -j3 -f Makefile.wwp-stream "$dir/entry.elf" BUILD_ID="$2" KUI_WINCE_CDDA_WWP_KERNEL="$tag" KUI_CE_SCI3=1 \
        KUI_CE_CDDA_RUNS=1 KUI_CE_CDDA_VRAM_DMA=1 KUI_CE_CDDA_VRAM_READ=1 KUI_CE_REPORT_SAVE=1 KUI_CE_CDDA_QUARTZ=1 \
        KUI_CE_CDDA_COMPACT=1 KUI_CE_SFD_PROOF=1 ${3:-} >"$OUT/$1.log" 2>&1
    python3 -B tools/runtime_package.py build "$dir/entry.elf" "$OUT/$1.kui" --build-id "$2" >>"$OUT/$1.log"
    cp -r "$dir" "$OUT/$1"
}
one surfer3 "$old"
test "$(sha256sum <"$OUT/surfer3.kui" | cut -d' ' -f1)" = 92e0099b88d99d322a1d9f9ff1a65cf6f3a6ccbe0501c08e3432e605d079d8bc
echo "Surfer 3 rebuilt: the delivered bytes ($old)"
one window "$new" "$WINDOW"
# The same settings under Surfer 3's build ID: what is left is the change itself.
one window-oldid "$old" "$WINDOW"
sha256sum "$OUT"/*.kui
echo "build ID $new"
