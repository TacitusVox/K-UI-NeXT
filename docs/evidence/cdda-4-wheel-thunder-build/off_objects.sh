#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# With the round's switches taken out, the five K-UI objects of Dreamcast code are those of the tree before the round.
# Each file is compiled by the line that Makefile.dc gives for it, in each tree, without its debug lines (-g0).
# usage: off_objects.sh TREE BEFORE WORK SWITCH...     e.g. SWITCH = KUI_NATIVE_SHORT_START
set -e
T=$(readlink -f "$1");B=$(readlink -f "$2");mkdir -p "$3";W=$(readlink -f "$3");shift 3
for f in src/apps/games_retail src/core/vmu_native_heap src/core/vmu_native_layout src/core/vmu_native_resolution_cache src/core/native_direct_start;do
  for t in on off before;do
    d=$T;[ $t = before ] && d=$B
    ( cd "$d";source .deps/kos/environ.sh >/dev/null 2>&1;export PATH=$d/.deps/sh-elf/bin:$PATH
      line=$(make -n -B -f Makefile.dc BUILD_ID=000000000000 build/dc/$f.o 2>/dev/null | grep -E " -c $f\.c ")
      if [ $t = off ];then for s in "$@";do line=$(echo "$line" | sed "s/ -D$s=1//");done;fi
      line=$(echo "$line" | sed "s# -o [^ ]*# -o $W/$t.o#;s# -MMD -MP##;s#$d/#/tree/#g")
      line=$(echo "$line" | sed "s#'\"/tree/#'\"$B/#")   # the one path that a macro names: the same file for all three
      eval "nice $line -g0" )
  done
  a=$(sha256sum < "$W/on.o" | cut -c1-16);b=$(sha256sum < "$W/off.o" | cut -c1-16);c=$(sha256sum < "$W/before.o" | cut -c1-16)
  [ "$b" = "$c" ] && r="switches off: as before" || r="switches off: DIFFERENT"
  [ "$a" = "$c" ] && s="as before" || s="new"
  echo "$f.o: $r ($b); switches on: $s"
done
rm -f "$W/on.o" "$W/off.o" "$W/before.o"
