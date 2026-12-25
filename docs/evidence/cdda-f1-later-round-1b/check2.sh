#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1b, check 2 (docs/cdda-f1-later-round-1b-spec.md 5): switch off. The reader built without
# TOY_EARLY_P2_FORM2 (build.sh off, label 76ed0379abc9) must equal 76ed0379abc9's bytes (931b2753...); beside it,
# vmu_native_discovery.c, vmu_native_resolution_cache.c and games_native_cache.inc (through games_retail.c)
# preprocessed without KUI_NATIVE_EARLY_P2_FORM2 equal 31305dc9's, whitespace aside (line markers dropped):
#   - the reader's lines: every compile line the off build ran for the two shared sources (the stage's and the
#     worker's);
#   - K-UI's lines: the base K-UI's compile lines for vmu_native_discovery.o, vmu_native_resolution_cache.o and
#     games_retail.o, from the base K-UI's build log made at 31305dc9 (whose Makefile.dc sets no form switch),
#     run in both trees with KallistiOS's environment.
# The build folder's generated headers are the new worktree's for both trees.
# usage: check2.sh NEW_WORKTREE BASE_WORKTREE OFF_BUILD_LOG BASE_GUI_BUILD_LOG
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
NEW=$(readlink -f ${1:?}); BASE=$(readlink -f ${2:?}); LOG=$(readlink -f ${3:?}); GUILOG=$(readlink -f ${4:?})
HERE=$(cd "$(dirname "$0")" && pwd)
echo "off build:  $(sha256sum < $NEW/build/f2-off/retail-toy-test-105.kui | cut -c1-64)"
echo "recorded:   931b27538297998d769f945ad4f717a0d1b2157cbdb8651555de729e8f1d8b8d"
cmp $NEW/build/f2-off/retail-toy-test-105.kui $HERE/../cdda-f1-later-round-2/retail-native-cdda-76ed0379abc9.kui \
  && echo "PASS switch off: byte-identical to 76ed0379abc9" || echo "FAIL switch off differs"
T=$(mktemp -d); trap 'rm -rf "${T:?}"' EXIT
# Some compile lines print over two lines (a flag value ends in a newline): join a line that starts with " -".
awk '/^ -/ {sub(/ \\$/,"",prev); prev=prev $0; next} {if(prev!="") print prev; prev=$0} END {print prev}' $LOG |
  grep -E '^sh-elf-gcc .* -c src/core/vmu_native_(discovery|resolution_cache)\.c -o build/f2-off/' > $T/lines
echo "reader compile lines for the two shared sources in the off build: $(wc -l < $T/lines)"
grep -E -- '^kos-cc .* -c src/(core/vmu_native_discovery|core/vmu_native_resolution_cache|apps/games_retail)\.c -o build/dc/' \
  $GUILOG >> $T/lines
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
[ $n -gt 0 ] && [ $bad = 0 ] && echo "PASS preprocessed without the switch: equal to 31305dc9's in $n of $n" || echo "FAIL $bad of $n differ"
