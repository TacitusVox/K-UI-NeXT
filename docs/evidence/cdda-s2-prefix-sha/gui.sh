#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Fix S2, check 8 (docs/cdda-s2-prefix-sha-spec.md 7): the K-UI of the delivered commit and its linked checks, in a
# fresh clean worktree (wtD). Round 3's gui.sh for a K-UI-only round (no reader is built or delivered):
#   check-gui-lines, reader-inputs; the K-UI build and package (boot.kui a copy of runtime.kui); runtime_package verify
#   on the K-UI and the two installed CD music readers; --verify-gui against the staged non-GUI software; the switch's
#   reach in K-UI's compile log (check 2); K-UI's route test with the synthetic modules, then with the actual CD music
#   reader 75805fbde542 and CART lease reader be05b52800ec; make test-game-vga.
# usage: SCRATCH=<dir> gui.sh COMMIT
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
S=${SCRATCH:?set SCRATCH to a scratch directory}; R=$S/gui; L=$R/logs; mkdir -p $L
HERE=$(cd "$(dirname "$0")" && pwd); EV=$(readlink -f $HERE/..)
GEN=$EV/cdda-disc-check-a1/retail-native-cdda-75805fbde542.kui
CART=$EV/cdda-early-sdk-cart-lease/retail-native-cdda-cart-be05b52800ec.kui
[ -d $R/wtD ] || git -C "$HERE" worktree add --detach $R/wtD $1 >/dev/null 2>&1; ln -sfn /home/user/K-UI-NeXT/.deps $R/wtD/.deps
step() { name=$1; shift; "$@" > $L/$name.log 2>&1; rc=$?; [ $rc = 0 ] && echo "ok   $name" || echo "FAIL $name (exit $rc)"; }
cd $R/wtD; C=$(git rev-parse HEAD); B=${C:0:12}
export TMPDIR=$S/tmp; mkdir -p $TMPDIR
echo "commit $C; build $B; worktree changes: $(git status --porcelain --untracked-files=no | wc -l)"
echo "CD music reader $(sha256sum < $GEN | cut -c1-64); CART lease reader $(sha256sum < $CART | cut -c1-64)"
step check-gui-lines python3 tools/check_gui_lines.py
step reader-inputs bash -c 'test "$(python3 tools/stage_distribution.py --print-reader-inputs)" = "$(python3 -c "import json;print(json.load(open(\"config/distribution.json\"))[\"reader_inputs_sha256\"])")"'
step gui-build bash tools/build_distribution_gui.sh --candidate
step gui-package python3 tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id $B
cp runtime.kui boot.kui
step gui-verify python3 tools/runtime_package.py verify runtime.kui
step boot-verify python3 tools/runtime_package.py verify boot.kui
step reader-verify python3 tools/runtime_package.py verify $GEN
step cart-verify python3 tools/runtime_package.py verify $CART
step switch-reach python3 -I -c "
import re,sys
lines=[l for l in open(sys.argv[1]) if '-DKUI_BUILD_ID' in l and ' -c ' in l]
src=lambda l:(re.findall(r'(src/[^ ]+\.c)\b',l) or ['?'])[-1]
print('compile lines with K-UI flags (-DKUI_BUILD_ID): %d'%len(lines))
for f in ('-DKUI_NATIVE_ZERO_TAIL_MARKS=1','-DKUI_NATIVE_ZERO_TAIL=1','-DKUI_NATIVE_ZERO_TAIL_ALLOWED=1','-DKUI_NATIVE_LATE_ROUTE=1','-DKUI_NATIVE_LATE_ROUTE_ALLOWED=1'):
    on=[src(l) for l in lines if f in l]
    print('  with %s: %d%s'%(f,len(on),'' if len(on)>8 else ': '+'  '.join(on)))" $L/gui-build.log
step zero-tail-line bash -c "grep -c -a -e 'reviewed zero tail; executable' runtime.kui"
STAGE=$(mktemp -d $L/stage.XXXXXX)
step stage-output python3 tools/stage_distribution.py --output $STAGE
step verify-gui python3 tools/stage_distribution.py --verify-gui runtime.kui --stage $STAGE
rm -rf $STAGE
step route-synthetic make test-games-native-cdda-route
step route-packaged make test-games-native-cdda-route CDDA_READER_MODULE=$GEN CDDA_CART_MODULE=$CART
step game-vga make test-game-vga
sha256sum runtime.kui boot.kui
cmp runtime.kui boot.kui && echo "boot.kui = runtime.kui"
ls -l runtime.kui
echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)"
echo done
