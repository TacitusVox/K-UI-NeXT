#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Checks low-keep-vblank.patch (docs/cdda-freestyle-study.md 6.2) without applying it to the tree and without a build:
# the list's host test in both forms on the owner's program, and a dry run of the everyday reader's recipe.
# usage: B2_CORPUS=<the folder that holds games/> bash patch_check.sh TREE > outputs/patch-check.txt
#   TREE: a checkout with .deps. Copies of the few files the patch touches go to a temporary folder, deleted at the end.
set -e
H=$(cd "$(dirname "$0")" && pwd); W=$(readlink -f "${1:?usage: patch_check.sh TREE}")
D=${B2_CORPUS:?}/games/464-T40214D-50-FREESTYLE-SCOOTER; X=$(mktemp -d); trap 'rm -rf "${X:?}"' EXIT
mkdir -p "$X/t/src/core" "$X/t/tests"; cp -r "$W/include" "$X/t/"; cp "$W"/src/core/{hash,data}.c "$X/t/src/core/"
cp "$W"/tests/test_game_low_keep.{c,py} "$W/tests/test_stage_low_keep.py" "$X/t/tests/"; cp "$W/Makefile.vmu-native-toy-suite" "$X/t/"
(cd "$X/t" && patch -p1 -s < "$H/low-keep-vblank.patch" && python3 -I tests/test_game_low_keep.py "$D/1ST_READ.BIN" "$D/IP.BIN")
sed "s#^include Makefile.vmu-native-toy-suite\$#include $X/t/Makefile.vmu-native-toy-suite#" "$W/Makefile.vmu-native-toy-suite-sci3-test" > "$X/new.mk"
cd "$W"; source .deps/kos/environ.sh >/dev/null 2>&1 || true
export PATH=$W/.deps/sh-elf/bin:$PATH PYTHONDONTWRITEBYTECODE=1
dry() { # makefile output [switches]: the command of ../cdda-run-fix/build.sh with recipes/standard, printed and not run
  local mk=$1 out=$2; shift 2
  make -n -B -f "$mk" $(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt) \
    TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 \
    TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 \
    TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 \
    TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1 $(cat docs/evidence/cdda-run-fix/recipes/standard) \
    BUILD_ID=000000000000 BUILD="$X/build" KUI_SCI3=1 KUI_CDDA_RUN=1 "$@" "$X/build/retail-toy-test-105.kui" 2>"$X/err" | sed "s#$X/t/##g" > "$out"
}
dry Makefile.vmu-native-toy-suite-sci3-test "$X/tree.txt"; dry "$X/new.mk" "$X/off.txt"; dry "$X/new.mk" "$X/on.txt" TOY_LOW_KEEP_VBLANK=1
python3 -I - "$X" <<'PY'
import sys
t, o, n = [open(f'{sys.argv[1]}/{f}.txt').read().splitlines() for f in ('tree', 'off', 'on')]
S = ' -DKUI_LOW_KEEP_VBLANK=1'; G = [l for l in n if l.startswith('sh-elf-gcc')]
print('dry run, switch off: the same', len(o), 'commands as the tree without the patch:', o == t)
print('dry run, switch on:', len(G), 'compiler commands,', sum(S in l for l in G), 'with the switch; the same ones that have the list:',
      [S in l for l in G] == ['-DKUI_GAME_LOW_KEEP=1' in l for l in G])
print('and without the switch they are the tree\'s:', [l.replace(S, '') for l in G] == [l for l in t if l.startswith('sh-elf-gcc')])
PY
for v in "TOY_LOW_KEEP_VBLANK=2" "TOY_LOW_KEEP=0 TOY_LOW_KEEP_VBLANK=1"; do dry "$X/new.mk" /dev/null $v || true; echo "$v: $(grep -o 'TOY_LOW_KEEP_VBLANK .*' "$X/err" | head -1)"; done
