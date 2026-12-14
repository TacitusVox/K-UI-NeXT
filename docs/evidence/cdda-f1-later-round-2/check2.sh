#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 2, check 2 (docs/cdda-f1-later-round-2-spec.md 5): switch off. The reader built without
# TOY_HEAP_CALL (build.sh off, label 005d600b1889) must equal 005d600b1889's bytes (d48d8fda...); beside it,
# vmu_native_heap.c and games_native_cache.inc preprocessed without KUI_NATIVE_HEAP_RESTART_CALL equal e3690f64's,
# whitespace aside (preprocessor line markers dropped):
#   - the reader's lines: every compile line the off build ran for vmu_native_heap.c (the stage's and the worker's);
#     games_native_cache.inc is K-UI's only;
#   - K-UI's lines: the base K-UI's compile line for vmu_native_heap.o and for games_retail.o (which includes
#     games_native_cache.inc), from the base K-UI's build log made at e3690f64, whose Makefile.dc sets no call
#     switch, run in both trees with KallistiOS's environment.
# The build folder's generated headers are the new worktree's for both trees.
# usage: check2.sh NEW_WORKTREE BASE_WORKTREE OFF_BUILD_LOG BASE_GUI_BUILD_LOG
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
NEW=$(readlink -f ${1:?}); BASE=$(readlink -f ${2:?}); LOG=$(readlink -f ${3:?}); GUILOG=$(readlink -f ${4:?})
HERE=$(cd "$(dirname "$0")" && pwd)
echo "off build:  $(sha256sum < $NEW/build/hc-off/retail-toy-test-105.kui | cut -c1-64)"
echo "recorded:   d48d8fda3af5d052c8fe64bc5aa70a2a02bc2fb0ba7a3f0dbf664b28519d79a8"
cmp $NEW/build/hc-off/retail-toy-test-105.kui $HERE/../cdda-f1-later-round-1/retail-native-cdda-005d600b1889.kui \
  && echo "PASS switch off: byte-identical to 005d600b1889" || echo "FAIL switch off differs"
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
# Some compile lines print over two lines (a flag value ends in a newline): join a line that starts with " -".
awk '/^ -/ {sub(/ \\$/,"",prev); prev=prev $0; next} {if(prev!="") print prev; prev=$0} END {print prev}' $LOG |
  grep -E '^sh-elf-gcc .* -c src/core/vmu_native_heap\.c -o build/hc-off/' > $T/lines
echo "reader compile lines for vmu_native_heap.c in the off build: $(wc -l < $T/lines)"
# K-UI's lines, as the base K-UI's build ran them.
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
[ $n -gt 0 ] && [ $bad = 0 ] && echo "PASS preprocessed without the switch: equal to e3690f64's in $n of $n" || echo "FAIL $bad of $n differ"
