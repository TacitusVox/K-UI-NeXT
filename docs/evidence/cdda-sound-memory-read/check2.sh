#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The sound-memory read, check 2 (docs/cdda-sound-memory-read-spec.md 7): preprocessing with the switch off. Fix S5's
# check2.sh (docs/evidence/cdda-s5-cached-route-bind/check2.sh) with this round's switch and changed files. Every
# translation unit (.c and .S compile lines) of every recipe in the S1 spec's recipes.sh (the source inventory of
# 11 December, A1's CD music recipe, the CART lease recipe, K-UI's runtime and the others), and of two more dry runs
# (round 2b's reader recipe, 9d30e9155a1e, this round's base; and S5's, 713ffc33dbcf, the installed CD music reader),
# none of which sets the new switch, preprocessed without KUI_NATIVE_GD_SOUND_READ in the new tree and in the base
# tree, must be equal, line markers and whitespace aside (-E -P, runs of blanks folded). Each unit that opens a
# changed file (retail_gd.c, retail_async.c, vmu_native_trace_hooks.S, vmu_native_passive_stage.inc) is counted. Nothing
# is compiled. The six headers a build generates from its linked parts are given to both trees alike (-idirafter),
# one copy each, from the GEN_DIRs. A unit whose preprocessing fails in both trees with the same message is listed
# apart, never counted as equal; one of those that opens a changed file is rerun with its generated header found
# in the GEN_DIRs (any folder below them), named in the output.
# usage: check2.sh NEW_TREE BASE_TREE SCRATCH GEN_DIR...
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
NEW=$(readlink -f ${1:?}); BASE=$(readlink -f ${2:?}); S=$(readlink -f ${3:?}); shift 3; mkdir -p $S/dry $S/gen
for h in game_stack_symbols.h hook_putback_symbols.h vmu_maple_observe_symbols.h vmu_maple_observe_legacy_symbols.h \
         smash_menu_return_symbols.h disc_vmu_worker_symbols.h; do
  for g in "$@"; do [ -f $g/$h ] && { cp $g/$h $S/gen/$h; break; }; done; [ -f $S/gen/$h ] || { echo "no $h"; exit 1; }
  echo "generated header $h from $(basename $(dirname $g))/$(basename $g): $(sha256sum < $S/gen/$h | cut -c1-16)"; done
echo "# check 2: new $(git -C $NEW rev-parse --short=12 HEAD) (worktree changes $(git -C $NEW status --porcelain --untracked-files=no | wc -l)), base $(git -C $BASE rev-parse --short=12 HEAD)"
SPEC=$NEW/docs/evidence/cdda-s1-zero-tail-cache-spec
WT=$NEW DRY=$S/dry bash $SPEC/recipes.sh > $S/recipes-new.txt 2>&1
echo "recipes.sh dry runs at the new tree: $(grep -c '^==' $S/recipes-new.txt) recipes; equal to the spec's outputs/recipes.txt: $(cmp -s $S/recipes-new.txt $SPEC/outputs/recipes.txt && echo yes || echo NO)"
SW="$(cat $NEW/docs/evidence/cdda-edc-study-2026-12-05/switches.txt)"
R1B="TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1"
A1="TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1"
dry() { (cd $NEW && make -n -B -f Makefile.vmu-native-toy-suite $SW $R1B $A1 "$@" 2>&1 | sed -e :a -e '/\\$/N; s/\\\n//; ta'); }
dry TOY_HEAP_DIRECT=1 BUILD_ID=9d30e9155a1e BUILD=build/c2-r2b build/c2-r2b/retail-toy-test-105.kui > $S/dry/dry-r2b.txt
dry TOY_ZERO_TAIL_CACHED=1 TOY_ROUTE_BIND_CACHED=1 BUILD_ID=713ffc33dbcf BUILD=build/c2-s5 build/c2-s5/retail-toy-test-105.kui > $S/dry/dry-s5.txt
echo "extra dry runs: round 2b's recipe $(grep -cE ' -c [^ ]+\.(c|S)( |$)' $S/dry/dry-r2b.txt) compile lines; S5's $(grep -cE ' -c [^ ]+\.(c|S)( |$)' $S/dry/dry-s5.txt)"
grep -h '' $S/dry/dry-*.txt | grep -E '^(sh-elf-gcc|kos-cc) .* -c [^ ]+\.(c|S)( |$)' | sort -u > $S/lines
echo "compile lines (sh-elf-gcc and kos-cc, .c and .S, all recipes, unique): $(wc -l < $S/lines); with the new switch: $(grep -c -- '-DKUI_NATIVE_GD_SOUND_READ' $S/lines)"
set +u; source /home/user/K-UI-NeXT/.deps/kos/environ.sh >/dev/null 2>&1
CHANGED='(retail_gd\.c|retail_async\.c|vmu_native_trace_hooks\.S|vmu_native_passive_stage\.inc)'
n=0; eq=0; bad=0; both=0; opens=0; : > $S/detail
while IFS= read -r line; do
  n=$((n+1))
  cmd=$(echo "$line" | sed -E 's/ -MMD//; s/ -MP//; s/ -MF [^ ]+//; s/ -o [^ ]+//; s/ -c / -E -P /; s/ -flto//; s/ -fcallgraph-info=su//; s/ -fstack-usage//')" -idirafter $S/gen"
  mark=$(echo "$line" | sed -E 's/ -MMD//; s/ -MP//; s/ -MF [^ ]+//; s/ -o [^ ]+//; s/ -c / -E /; s/ -flto//; s/ -fcallgraph-info=su//; s/ -fstack-usage//')" -idirafter $S/gen"
  src=$(echo "$line" | grep -oE ' -c [^ ]+' | cut -c5-)
  (cd $NEW && set -o pipefail && eval "$cmd" 2>$S/new.err | tr -s ' \t\n' ' ' > $S/new.i); rn=$?
  (cd $BASE && set -o pipefail && eval "$cmd" 2>$S/base.err | tr -s ' \t\n' ' ' > $S/base.i); rb=$?
  o=$(cd $NEW && eval "$mark" 2>/dev/null | grep -cE '^# [0-9]+ "[^"]*'"$CHANGED"'"')
  case $src in *retail_gd.c|*retail_async.c|*vmu_native_trace_hooks.S) o=$((o+1));; esac
  [ "${o:-0}" -gt 0 ] && { opens=$((opens+1)); tag=opens; } || tag=-
  if [ $rn = 0 ] && [ $rb = 0 ] && [ -s $S/new.i ] && cmp -s $S/new.i $S/base.i; then eq=$((eq+1)); r=equal
  elif [ $rn != 0 ] && [ $rb != 0 ] && cmp -s $S/new.err <(sed "s#$BASE#$NEW#g" $S/base.err); then both=$((both+1)); r="fails alike: $(head -1 $S/new.err | sed "s#$NEW/##g" | cut -c1-120)"
    echo "$line" >> $S/alike-lines
  else bad=$((bad+1)); r=DIFFERENT; fi
  echo "$src $tag $r" >> $S/detail
done < $S/lines
echo "units: $n; equal $eq; fail alike in both trees $both; different $bad; units that open a changed file: $opens"
echo "units that open a changed file (source, count of compile lines, result):"
grep ' opens ' $S/detail | sort | uniq -c | sed 's/^ */  /'
[ $bad = 0 ] && echo "PASS preprocessed without the switch: equal to the base's in every unit that preprocesses" || { echo "FAIL $bad differ:"; grep DIFFERENT $S/detail | sed 's/^/  /'; }
[ $both = 0 ] || { echo "units that fail alike (both trees, same message):"; grep 'fails alike' $S/detail | sort | uniq -c | sed 's/^ */  /'; }
# The units that fail alike and open a changed file: rerun with the header they lack.
echo "units that fail alike and open a changed file, rerun with their generated header:"
k=0
while IFS= read -r line; do
  src=$(echo "$line" | grep -oE ' -c [^ ]+' | cut -c5-)
  cmd=$(echo "$line" | sed -E 's/ -MMD//; s/ -MP//; s/ -MF [^ ]+//; s/ -o [^ ]+//; s/ -c / -E -P /; s/ -flto//; s/ -fcallgraph-info=su//; s/ -fstack-usage//')" -idirafter $S/gen"
  missing=$(cd $NEW && eval "$cmd" 2>&1 >/dev/null | grep -oE "[a-z0-9_]+\.h: No such file" | head -1 | cut -d: -f1)
  grep -qE "$CHANGED" <<<"$src" || { (cd $NEW && eval "$(echo "$cmd" | sed 's/ -E -P / -E -M -MG /')" 2>/dev/null | grep -qE "$CHANGED") || continue; }
  k=$((k+1)); extra=""
  while [ -n "$missing" ]; do
    found=$(find "$@" -name "$missing" 2>/dev/null | head -1)
    [ -n "$found" ] || { echo "  $src: no $missing in the GEN_DIRs"; break; }
    extra="$extra -idirafter $(dirname $found)"; echo "  $src: $missing from $(basename $(dirname $(dirname $found)))/$(basename $(dirname $found)) ($(sha256sum < $found | cut -c1-16))"
    missing=$(cd $NEW && eval "$cmd $extra" 2>&1 >/dev/null | grep -oE "[a-z0-9_]+\.h: No such file" | head -1 | cut -d: -f1)
    [ "$missing" = "$(basename $found)" ] && break
  done
  (cd $NEW && set -o pipefail && eval "$cmd $extra" 2>$S/new.err | tr -s ' \t\n' ' ' > $S/new.i); rn=$?
  (cd $BASE && set -o pipefail && eval "$cmd $extra" 2>$S/base.err | tr -s ' \t\n' ' ' > $S/base.i); rb=$?
  [ $rn = 0 ] && [ $rb = 0 ] && [ -s $S/new.i ] && cmp -s $S/new.i $S/base.i && echo "    PASS equal ($(wc -c < $S/new.i) bytes)" || echo "    FAIL (exit new $rn base $rb): $(head -1 $S/new.err | sed "s#$NEW/##g" | cut -c1-120)"
done < <(cat $S/alike-lines 2>/dev/null)
echo "rerun: $k"
