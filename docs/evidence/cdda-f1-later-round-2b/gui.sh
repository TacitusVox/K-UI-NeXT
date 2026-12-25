#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 2b (docs/cdda-f1-later-round-2b-spec.md 5, 6): the K-UI of the delivered commit and its
# linked checks, in a fresh clean worktree (wtD). Round 3's gui.sh, with this round's switch in the reach check, the
# two new log lines in the strings check, and the round's reader rebuilt in the same worktree (build.sh new LABEL),
# which must give the reader passed as NEW_READER:
#   check-gui-lines, reader-inputs; the K-UI build and package (boot.kui a copy of runtime.kui); runtime_package
#   verify on the K-UI and the new reader; --verify-gui against the staged non-GUI software; the switches' reach in
#   K-UI's compile receipt; the title route's strings (the CART route kept); K-UI's route test with the synthetic
#   modules, then K-UI's production admission of the exact new reader on the CD music route with be05b52800ec's
#   actual bytes on the title route (check 4's last part); make test-game-vga (check 7).
# usage: SCRATCH=<dir> gui.sh COMMIT NEW_READER.kui TITLE_READER.kui READER_LABEL
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
S=${SCRATCH:?set SCRATCH to a scratch directory}; R=$S/gui; L=$R/logs; mkdir -p $L
GEN=$(readlink -f $2); CART=$(readlink -f $3)
HERE=$(cd "$(dirname "$0")" && pwd)
[ -d $R/wtD ] || git -C "$HERE" worktree add --detach $R/wtD $1 >/dev/null 2>&1; ln -sfn /home/user/K-UI-NeXT/.deps $R/wtD/.deps
step() { name=$1; shift; "$@" > $L/$name.log 2>&1; rc=$?; [ $rc = 0 ] && echo "ok   $name" || echo "FAIL $name (exit $rc)"; }
cd $R/wtD; C=$(git rev-parse HEAD); B=${C:0:12}
echo "commit $C; build $B; worktree changes: $(git status --porcelain --untracked-files=no | wc -l)"
echo "CD music reader $(sha256sum < $GEN | cut -c1-64); title reader $(sha256sum < $CART | cut -c1-64)"
step check-gui-lines python3 tools/check_gui_lines.py
step reader-inputs bash -c 'test "$(python3 tools/stage_distribution.py --print-reader-inputs)" = "$(python3 -c "import json;print(json.load(open(\"config/distribution.json\"))[\"reader_inputs_sha256\"])")"'
step gui-build bash tools/build_distribution_gui.sh --candidate
step gui-package python3 tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id $B
cp runtime.kui boot.kui
step gui-verify python3 tools/runtime_package.py verify runtime.kui
step reader-verify python3 tools/runtime_package.py verify $GEN
step cart-verify python3 tools/runtime_package.py verify $CART
step gui-receipt cat build/kui-runtime.compile.json
step switch-reach python3 -I -c "
import re,sys
lines=[l for l in open(sys.argv[1]) if '-DKUI_BUILD_ID' in l and ' -c ' in l]
src=lambda l:(re.findall(r'(src/[^ ]+\.c)\b',l) or ['?'])[-1]
print('compile lines with K-UI flags (-DKUI_BUILD_ID): %d'%len(lines))
for f in ('-DKUI_NATIVE_PD107=1','-DKUI_NATIVE_PD107_DISCOVERY=1','-DKUI_NATIVE_PD107_ALLOWED=1','-DKUI_NATIVE_PD107_RAM_END_ALLOWED=1','-DKUI_NATIVE_PD107_RAM_END=1','-DKUI_NATIVE_ZERO_TAIL=1','-DKUI_NATIVE_ZERO_TAIL_ALLOWED=1','-DKUI_NATIVE_HEAP_RESTART_CALL=1','-DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1','-DKUI_NATIVE_EARLY_P2_FORM2=1','-DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1','-DKUI_NATIVE_LATE_ROUTE=1','-DKUI_NATIVE_LATE_ROUTE_ALLOWED=1','-DKUI_NATIVE_HEAP_RESTART_DIRECT=1','-DKUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED=1'):
    on=[src(l) for l in lines if f in l]
    print('  with %s: %d%s'%(f,len(on),'' if len(on)>8 else ': '+'  '.join(on)))
print('  vmu_native_discovery_pd107.c with -DKUI_GUI_DIGEST_REUSE=1: %d'%sum(1 for l in lines if 'vmu_native_discovery_pd107.c' in l and '-DKUI_GUI_DIGEST_REUSE=1' in l))" $L/gui-build.log
step title-strings bash -c "grep -c -a -e 'retail-native-cdda-cart.kui' -e 'CART lease route 1' -e 'CART lease reader' runtime.kui"
step new-line bash -c "grep -c -a -e 'Native reader: second heap start, DIRECT32' -e 'Native reader: the game starts its DIRECT32 heap again; this reader does not follow it' runtime.kui"
STAGE=$(mktemp -d $L/stage.XXXXXX)
step stage-output python3 tools/stage_distribution.py --output $STAGE
step verify-gui python3 tools/stage_distribution.py --verify-gui runtime.kui --stage $STAGE
step route-synthetic make test-games-native-cdda-route
step route-packaged make test-games-native-cdda-route CDDA_READER_MODULE=$GEN CDDA_CART_MODULE=$CART
step game-vga make test-game-vga
step reader-build env REPO=$R/wtD bash $HERE/build.sh new ${4:?reader label}
sha256sum build/r2b-new/retail-toy-test-105.kui
cmp build/r2b-new/retail-toy-test-105.kui $GEN && echo "reader rebuilt here = NEW_READER"
sha256sum runtime.kui boot.kui
cmp runtime.kui boot.kui && echo "boot.kui = runtime.kui"
ls -l runtime.kui
echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)"
echo done
