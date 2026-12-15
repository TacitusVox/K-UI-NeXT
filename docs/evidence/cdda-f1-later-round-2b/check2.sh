#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 2b, check 2 (docs/cdda-f1-later-round-2b-spec.md 0, 5): switch off. The reader built without
# TOY_HEAP_DIRECT (build.sh off, label 75805fbde542) must equal A1's bytes (b284a4a3...); beside it,
# vmu_native_heap.c, vmu_native_resolution_cache.c and games_native_cache.inc (through games_retail.c) preprocessed
# without KUI_NATIVE_HEAP_RESTART_DIRECT equal the base's (the merge 92923eef), whitespace aside (line markers dropped, every space, tab and newline removed: the new tree breaks one line at a "#if" whose body the switch leaves out):
#   - the reader's lines: every compile line the off build ran for vmu_native_heap.c and
#     vmu_native_resolution_cache.c (if any);
#   - K-UI's lines: the base K-UI's compile lines for the three objects, from the base K-UI's build log made at the
#     merge (check 1; its Makefile.dc sets no DIRECT switch), run in both trees with KallistiOS's environment.
# The build folder's generated headers are the new worktree's for both trees. Round 3's check2.sh with these files.
# usage: check2.sh NEW_WORKTREE BASE_WORKTREE OFF_BUILD_LOG BASE_GUI_BUILD_LOG
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
NEW=$(readlink -f ${1:?}); BASE=$(readlink -f ${2:?}); LOG=$(readlink -f ${3:?}); GUILOG=$(readlink -f ${4:?})
HERE=$(cd "$(dirname "$0")" && pwd)
echo "# at $(git -C $NEW rev-parse HEAD) (worktree changes: $(git -C $NEW status --porcelain --untracked-files=no | wc -l)); base $(git -C $BASE rev-parse HEAD)"
echo "off build:  $(sha256sum < $NEW/build/r2b-off/retail-toy-test-105.kui | cut -c1-64)"
echo "recorded:   b284a4a39e9e2c6f3b46c17cdb4f6b5815bf21f8cbc3e691d3838bbd361443dd"
cmp $NEW/build/r2b-off/retail-toy-test-105.kui $HERE/../cdda-disc-check-a1/retail-native-cdda-75805fbde542.kui \
  && echo "PASS switch off: byte-identical to 75805fbde542" || echo "FAIL switch off differs"
T=$(mktemp -d); trap 'rm -rf "${T:?}"' EXIT
awk '/^ -/ {sub(/ \\$/,"",prev); prev=prev $0; next} {if(prev!="") print prev; prev=$0} END {print prev}' $LOG |
  grep -E '^sh-elf-gcc .* -c src/core/(vmu_native_heap|vmu_native_resolution_cache)\.c -o build/r2b-off/' > $T/lines
echo "reader compile lines for vmu_native_heap.c and vmu_native_resolution_cache.c in the off build: $(wc -l < $T/lines)"
grep -E -- '^kos-cc .* -c src/(core/vmu_native_heap|core/vmu_native_resolution_cache|apps/games_retail)\.c -o build/dc/' $GUILOG >> $T/lines
set +u; source /home/user/K-UI-NeXT/.deps/kos/environ.sh >/dev/null 2>&1
echo "compile lines in all (reader and K-UI): $(wc -l < $T/lines)"
n=0; bad=0
while IFS= read -r line; do
  n=$((n+1)); src=$(echo "$line" | grep -oE 'src/[a-z]+/[a-z_]+\.c'); out=$(echo "$line" | grep -oE '\-o [^ ]+' | cut -c4-)
  cmd=$(echo "$line" | sed -E 's/ -MMD -MP//; s/ -MMD//; s/ -MP//; s/ -MF [^ ]+//; s/ -o [^ ]+//; s/ -c / -E -P /; s/ -flto//; s/ -fcallgraph-info=su//; s# -Ibuild/# -I'"$NEW"'/build/#g')
  (cd $NEW && eval "$cmd" 2>/dev/null | tr -d ' \t\n' > $T/new.$n) ; (cd $BASE && eval "$cmd" 2>/dev/null | tr -d ' \t\n' > $T/base.$n)
  if [ -s $T/new.$n ] && cmp -s $T/new.$n $T/base.$n; then r=equal; else r=DIFFERENT; bad=$((bad+1)); fi
  echo "  $src -> ${out:-?}: $r ($(wc -c < $T/new.$n) bytes)"
done < $T/lines
[ $n -gt 0 ] && [ $bad = 0 ] && echo "PASS preprocessed without the switch: equal to the base's in $n of $n" || echo "FAIL $bad of $n differ"
