#!/bin/sh
# Syntax check only (no link, no run): does the old low engine compile on a host compiler
# with the CD music New resident's own defines (mode 66) plus the three host-test switches?
# It answers spec 6.1's "[not established]" for the compile step. Nothing is written to the repository.
#   host_old66_syntax.sh REPO OUT
# Defines come from the delivered dry run (recipe/make-n/delivered.txt line 31: the compile of
# resident/src/loader/sci_stream.o), without the build label and the three embedded-file paths.
set -eu
REPO=${1:?repository}; OUT=${2:?output directory}
mkdir -p "$OUT"
sed -n 31p "$REPO/docs/evidence/cdda-sci3-port/recipe/make-n/delivered.txt" | tr ' ' '\n' | grep '^-D' \
  | grep -v 'KUI_BUILD_ID\|_BIN=\|_RELOC=' | tr '\n' ' ' > "$OUT/host-old66-flags.txt"
for src in src/loader/sci_stream.c src/loader/sci_sd_bus.c; do
  log="$OUT/host-old66-$(basename "$src" .c).log"
  # shellcheck disable=SC2046
  if cc -std=c11 -O1 -Wall -Wextra -fsyntax-only $(cat "$OUT/host-old66-flags.txt") -DKUI_BUILD_ID='"host"' \
       -DOLD_DRIVER -DKUI_RETAIL_ASYNC_TEST=1 -DKUI_SCI_STREAM_TEST=1 -DKUI_SCI_SD_TEST=1 \
       -I"$REPO/include" -I"$REPO/src/loader" "$REPO/$src" > "$log" 2>&1; then rc=0; else rc=$?; fi
  echo "$src rc=$rc diagnostics=$(wc -l < "$log")"
done
