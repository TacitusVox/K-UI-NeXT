#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Deep Fighter's reader with runs (docs/cdda-deep-fighter-run-reader.md): build it twice from COMMIT in a clean
# checkout, run its gates, and run the delivery checks. Run from the repository root with the SH toolchain set up
# (.deps/kos/environ.sh, .deps/sh-elf/bin on PATH).
# usage: build_and_check.sh COMMIT NEW_WORK_DIR INSTALLED_KUI
set -eu
commit=$(git rev-parse --verify "$1^{commit}"); work=$2; gui=$3
root=$(pwd); here=$root/docs/evidence/cdda-deep-fighter-run-reader; out=$here/outputs
label=$(printf %.12s "$commit"); name=retail-native-standalone.kui; recipe=Makefile.native-standalone-deep-fighter-test
default=resources/distribution/apps/games/$name
mkdir "$work"; git worktree add -q --detach "$work/source" "$commit"
trap 'git worktree remove --force "$work/source"' EXIT
ln -s "$root/.deps" "$work/source/.deps"
cd "$work/source"
# 1. Two builds of the same commit, the second with the gates.
( make -f $recipe BUILD_ID=$label BUILD="$work/one" "$work/one/$name" > "$work/one.log" 2>&1; echo $? > "$work/one.exit" ) &
( make -j2 -f $recipe BUILD_ID=$label BUILD="$work/two" deep-fighter-gates > "$work/two.log" 2>&1; echo $? > "$work/two.exit" ) &
# 2. The default reader still rebuilds to its delivered bytes from this commit.
( cd "$root"; python3 tools/build_standalone_runs.py "$work/default" --revision "$commit" --jobs 1 > "$work/default.log" 2>&1; echo $? > "$work/default.exit" ) &
wait
cd "$root"
for x in one two default; do test "$(cat "$work/$x.exit")" = 0 || { echo "FAIL: $x"; tail -20 "$work/$x.log"; exit 1; }; done
cmp "$work/one/$name" "$work/two/$name"
{
  echo "commit $commit, label $label"
  echo "== the package"; python3 tools/runtime_package.py verify "$work/two/$name"; sha256sum "$work/two/$name" | sed 's/ .*//'
  echo "two builds: the same bytes"
  echo "== room"; sh-elf-nm "$work/two/resident-sci.elf" | grep -E " _(end|__bss_end|_bss_start|_stack|_bss_end|bss_end)" || true
  sh-elf-size -A "$work/two/resident-sci.elf" | grep -E "^\.(text|rodata|data|bss)|^section"
  echo "== gates"; grep -E "^PASS|margin" "$work/two.log"
  echo "== the default reader from this commit"; tail -4 "$work/default.log"
} > "$out/build.txt"
{
  sh-elf-nm "$work/two/stage.elf" | grep -E " (T _kui_native_vga_handoff|b _native_vga_profile|r _kui_game_vga_profiles)$"
  make -s test-game-vga 2>&1 | tail -4
} > "$out/vga.txt"
python3 docs/evidence/cdda-b1-map-round/admission.py "$work/two/$name" "$default" --gui "$gui" > "$out/admission.txt"
python3 tools/check_gui_lines.py --installed-has 63b5e1f4 > "$out/installed-has.txt" 2>&1
PYTHONPATH=tools python3 tools/stage_distribution.py --print-reader-inputs > "$out/reader-inputs.txt"
sed -n '/^{/,$p' "$work/two.log" > "$out/page-and-package.txt"
cp "$work/two/$name" "$here/retail-native-standalone-$label.kui"
echo "PASS $label $(sha256sum "$here/retail-native-standalone-$label.kui" | cut -c1-64)"
