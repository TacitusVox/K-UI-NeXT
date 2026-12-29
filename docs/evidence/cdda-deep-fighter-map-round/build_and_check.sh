#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Deep Fighter's RAM map reader (docs/cdda-deep-fighter-map-round.md): build it twice from COMMIT in a clean checkout,
# run its gates and the delivery checks. From the repository root, with the SH toolchain set up.
# usage: build_and_check.sh COMMIT NEW_WORK_DIR INSTALLED_KUI
set -eu
commit=$(git rev-parse --verify "$1^{commit}"); work=$2; gui=$3
root=$(pwd); here=$root/docs/evidence/cdda-deep-fighter-map-round; out=$here/outputs
label=$(printf %.12s "$commit"); name=retail-native-standalone.kui; recipe=Makefile.native-standalone-ram-map-run-test
default=resources/distribution/apps/games/$name
mkdir "$work"; git worktree add -q --detach "$work/source" "$commit"; ln -s "$root/.deps" "$work/source/.deps"
( cd "$work/source"; make -f $recipe BUILD_ID=$label BUILD="$work/one" "$work/one/$name" > "$work/one.log" 2>&1; echo $? > "$work/one.exit" ) &
( cd "$work/source"; make -s -f $recipe BUILD_ID=$label BUILD="$work/two" ram-map-run-gates > "$work/two.log" 2>&1; echo $? > "$work/two.exit" ) &
( python3 tools/build_standalone_runs.py "$work/default" --revision "$commit" --jobs 1 > "$work/default.log" 2>&1; echo $? > "$work/default.exit" ) &
( make -s test-game-vga > "$work/vga.log" 2>&1; echo $? > "$work/vga.exit" ) &
wait
for x in one two default vga; do test "$(cat "$work/$x.exit")" = 0 || { echo "FAIL: $x"; tail -20 "$work/$x.log"; exit 1; }; done
cmp "$work/one/$name" "$work/two/$name"
{
  echo "commit $commit, label $label"
  echo "== the package"; python3 tools/runtime_package.py verify "$work/two/$name"; wc -c < "$work/two/$name"; sha256sum "$work/two/$name" | sed 's/ .*//'
  echo "two builds: the same bytes"
  echo "== room"; sh-elf-nm "$work/two/resident-sci.elf" | grep -E "__retail_resident_bss_end|__retail_hook_stack"
  echo "== gates"; grep -E "^PASS|margin|^RAM map" "$work/two.log"
  echo "== the everyday reader from this commit"; tail -4 "$work/default.log"
  echo "== VGA"; sh-elf-nm "$work/two/stage.elf" | grep -E " (T _kui_native_vga_handoff|b _native_vga_profile|r _kui_game_vga_profiles)$"; tail -3 "$work/vga.log"
  echo "== reader inputs"; PYTHONPATH=tools python3 tools/stage_distribution.py --print-reader-inputs
} > "$out/build.txt"
python3 docs/evidence/cdda-b1-map-round/admission.py "$work/two/$name" "$default" --gui "$gui" > "$out/admission.txt"
python3 tools/check_gui_lines.py --installed-has 63b5e1f4 > "$out/installed-has.txt" 2>&1
cp "$work/two/$name" "$here/retail-native-standalone-$label.kui"
echo "PASS $label $(sha256sum "$here/retail-native-standalone-$label.kui" | cut -c1-64)"
