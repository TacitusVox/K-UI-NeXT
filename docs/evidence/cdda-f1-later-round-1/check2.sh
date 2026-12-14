#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1, check 2 (docs/cdda-f1-later-round-1-spec.md 5): switch off. The reader built without
# TOY_ZERO_TAIL (build.sh off, label 36dda6dc085a) must equal 36dda6dc085a's bytes (9aab6ad6...); beside it,
# vmu_native_program.c and vmu_native_heap.c preprocessed without the switch equal fb41effd's, whitespace aside
# (preprocessor line markers dropped):
#   - the reader's lines: every compile line the off build ran for the two files (the stage's and the worker's);
#   - K-UI's lines: the base K-UI's compile line for each of the two objects (from the base K-UI's build log, made
#     at fb41effd, whose Makefile.dc sets no zero-tail switch), run in both trees with KallistiOS's environment.
# The build folder's generated headers are the new worktree's for both trees.
# usage: check2.sh NEW_WORKTREE BASE_WORKTREE OFF_BUILD_LOG BASE_GUI_BUILD_LOG
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
NEW=$(readlink -f ${1:?}); BASE=$(readlink -f ${2:?}); LOG=$(readlink -f ${3:?}); GUILOG=$(readlink -f ${4:?})
echo "off build:  $(sha256sum < $NEW/build/zt-off/retail-toy-test-105.kui | cut -c1-64)"
echo "recorded:   9aab6ad6e7f6b7bed3bfc14f0346e230ead640aeb206276d9d7860976b6115d1"
cmp $NEW/build/zt-off/retail-toy-test-105.kui \
  /home/user/K-UI-NeXT/docs/evidence/cdda-early-sdk-pd107-round-3/retail-native-cdda-36dda6dc085a.kui \
  && echo "PASS switch off: byte-identical to 36dda6dc085a" || echo "FAIL switch off differs"
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
# Some compile lines print over two lines (a flag value ends in a newline): join a line that starts with " -".
awk '/^ -/ {sub(/ \\$/,"",prev); prev=prev $0; next} {if(prev!="") print prev; prev=$0} END {print prev}' $LOG |
  grep -E '^sh-elf-gcc .* -c src/core/(vmu_native_program|vmu_native_heap)\.c -o build/zt-off/' > $T/lines
echo "reader compile lines for the two files in the off build: $(wc -l < $T/lines)"
# K-UI's lines, as the base K-UI's build ran them.
grep -E -- '^kos-cc .* -c src/core/(vmu_native_program|vmu_native_heap)\.c -o build/dc/' $GUILOG >> $T/lines
set +u; source /home/user/K-UI-NeXT/.deps/kos/environ.sh >/dev/null 2>&1
echo "compile lines in all (reader and K-UI): $(wc -l < $T/lines)"
n=0; bad=0
while IFS= read -r line; do
  n=$((n+1)); src=$(echo "$line" | grep -oE 'src/core/[a-z_]+\.c'); out=$(echo "$line" | grep -oE '\-o [^ ]+' | cut -c4-)
  cmd=$(echo "$line" | sed -E 's/ -MMD -MP//; s/ -MMD//; s/ -MP//; s/ -MF [^ ]+//; s/ -o [^ ]+//; s/ -c / -E -P /; s/ -flto//; s/ -fcallgraph-info=su//; s# -Ibuild/# -I'"$NEW"'/build/#g')
  (cd $NEW && eval "$cmd" 2>/dev/null | tr -s ' \t\n' ' ' > $T/new.$n) ; (cd $BASE && eval "$cmd" 2>/dev/null | tr -s ' \t\n' ' ' > $T/base.$n)
  if [ -s $T/new.$n ] && cmp -s $T/new.$n $T/base.$n; then r=equal; else r=DIFFERENT; bad=$((bad+1)); fi
  echo "  $src -> ${out:-?}: $r ($(wc -c < $T/new.$n) bytes)"
done < $T/lines
[ $n -gt 0 ] && [ $bad = 0 ] && echo "PASS preprocessed without the switch: equal to fb41effd's in $n of $n" || echo "FAIL $bad of $n differ"
