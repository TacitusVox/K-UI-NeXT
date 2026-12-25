#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 3, check 2 (docs/cdda-f1-later-round-3-spec.md 0, 5): switch off. The reader built without
# TOY_LATE_ROUTE (build.sh off, label ccc4bb8af0f3) must equal ccc4bb8af0f3's bytes (815e1f0d...); beside it,
# vmu_native_heap.c and games_native_cache.inc (through games_retail.c) preprocessed without KUI_NATIVE_LATE_ROUTE
# equal 8eec1e9b's, whitespace aside (line markers dropped):
#   - the reader's lines: every compile line the off build ran for vmu_native_heap.c (if any);
#   - K-UI's lines: the base K-UI's compile lines for vmu_native_heap.o and games_retail.o, from the base K-UI's
#     build log made at 8eec1e9b (whose Makefile.dc sets no late switch), run in both trees with KallistiOS's
#     environment.
# The build folder's generated headers are the new worktree's for both trees. Round 1b's check2.sh with these files.
# usage: check2.sh NEW_WORKTREE BASE_WORKTREE OFF_BUILD_LOG BASE_GUI_BUILD_LOG
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
NEW=$(readlink -f ${1:?}); BASE=$(readlink -f ${2:?}); LOG=$(readlink -f ${3:?}); GUILOG=$(readlink -f ${4:?})
HERE=$(cd "$(dirname "$0")" && pwd)
echo "off build:  $(sha256sum < $NEW/build/f3-off/retail-toy-test-105.kui | cut -c1-64)"
echo "recorded:   815e1f0dd32e8cf3cf03a38c2682c1455c7bc9f2cdb19f4ad927011768ac5267"
cmp $NEW/build/f3-off/retail-toy-test-105.kui $HERE/../cdda-f1-later-round-1b/retail-native-cdda-ccc4bb8af0f3.kui \
  && echo "PASS switch off: byte-identical to ccc4bb8af0f3" || echo "FAIL switch off differs"
T=$(mktemp -d); trap 'rm -rf "${T:?}"' EXIT
awk '/^ -/ {sub(/ \\$/,"",prev); prev=prev $0; next} {if(prev!="") print prev; prev=$0} END {print prev}' $LOG |
  grep -E '^sh-elf-gcc .* -c src/core/vmu_native_heap\.c -o build/f3-off/' > $T/lines
echo "reader compile lines for vmu_native_heap.c in the off build: $(wc -l < $T/lines)"
grep -E -- '^kos-cc .* -c src/(core/vmu_native_heap|apps/games_retail)\.c -o build/dc/' $GUILOG >> $T/lines
set +u; source /home/user/K-UI-NeXT/.deps/kos/environ.sh >/dev/null 2>&1
echo "compile lines in all (reader and K-UI): $(wc -l < $T/lines)"
n=0; bad=0
while IFS= read -r line; do
  n=$((n+1)); src=$(echo "$line" | grep -oE 'src/[a-z]+/[a-z_]+\.c'); out=$(echo "$line" | grep -oE '\-o [^ ]+' | cut -c4-)
  cmd=$(echo "$line" | sed -E 's/ -MMD -MP//; s/ -MMD//; s/ -MP//; s/ -MF [^ ]+//; s/ -o [^ ]+//; s/ -c / -E -P /; s/ -flto//; s/ -fcallgraph-info=su//; s# -Ibuild/# -I'"$NEW"'/build/#g')
  (cd $NEW && eval "$cmd" 2>/dev/null | tr -s ' \t\n' ' ' > $T/new.$n) ; (cd $BASE && eval "$cmd" 2>/dev/null | tr -s ' \t\n' ' ' > $T/base.$n)
  if [ -s $T/new.$n ] && cmp -s $T/new.$n $T/base.$n; then r=equal; else r=DIFFERENT; bad=$((bad+1)); fi
  echo "  $src -> ${out:-?}: $r ($(wc -c < $T/new.$n) bytes)"
done < $T/lines
[ $n -gt 0 ] && [ $bad = 0 ] && echo "PASS preprocessed without the switch: equal to 8eec1e9b's in $n of $n" || echo "FAIL $bad of $n differ"
