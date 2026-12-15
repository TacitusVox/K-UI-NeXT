#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# K-UI launch-preparation speed-up (docs/kui-launch-prep-speed-spec.md 9.7, 9.8, 3.7): the K-UI of the delivered
# commit and its linked checks, in a fresh clean worktree (wtD). S2's gui.sh with this round's reader pair and
# switches: check-gui-lines, reader-inputs; the K-UI build and package (boot.kui a copy of runtime.kui);
# runtime_package verify on the K-UI and the two installed CD music readers; --verify-gui against the staged non-GUI
# software; the switches' reach in K-UI's compile log; the timing file's new metric names in runtime.kui; the host
# checks (test-gui-launch-preparation with the scan index and K2 fixtures, test-games-native-cache); K-UI's route test
# with the synthetic modules, then with the installed CD music reader 713ffc33dbcf and the CART lease reader
# be05b52800ec; make test-game-vga.
# usage: SCRATCH=<dir> [REPO=<a checkout with the evidence>] gui.sh COMMIT
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
S=${SCRATCH:?set SCRATCH to a scratch directory}; R=$S/gui; L=$R/logs; mkdir -p $L
HERE=$(cd "$(dirname "$0")" && pwd); REPO=${REPO:-$(git -C "$HERE" rev-parse --show-toplevel)}; EV=$REPO/docs/evidence
GEN=$EV/cdda-s5-cached-route-bind/retail-native-cdda-713ffc33dbcf.kui
CART=$EV/cdda-early-sdk-cart-lease/retail-native-cdda-cart-be05b52800ec.kui
[ -d $R/wtD ] || git -C "$REPO" worktree add --detach $R/wtD $1 >/dev/null 2>&1; ln -sfn /home/user/K-UI-NeXT/.deps $R/wtD/.deps
step() { name=$1; shift; "$@" > $L/$name.log 2>&1; rc=$?; [ $rc = 0 ] && echo "ok   $name" || echo "FAIL $name (exit $rc)"; }
cd $R/wtD || exit 1; C=$(git rev-parse HEAD); B=${C:0:12}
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
for f in ('-DKUI_NATIVE_SCAN_INDEX=1','-DKUI_NATIVE_GMCACHE_LIST=1','-DKUI_SMASH_LAUNCH_TIMING=1'):
    on=[src(l) for l in lines if f in l]
    print('  with %s: %d%s'%(f,len(on),'' if len(on)>12 else ': '+'  '.join(on)))" $L/gui-build.log
step metric-names bash -c "grep -c -a -e 'scan_index_entries' runtime.kui && grep -c -a -e 'gmcache_skipped' runtime.kui"
STAGE=$(mktemp -d $L/stage.XXXXXX)
step stage-output python3 tools/stage_distribution.py --output $STAGE
step verify-gui python3 tools/stage_distribution.py --verify-gui runtime.kui --stage $STAGE
rm -rf "${STAGE:?}"
step launch-preparation make test-gui-launch-preparation
step native-cache make test-games-native-cache
step route-synthetic make test-games-native-cdda-route
step route-packaged make test-games-native-cdda-route CDDA_READER_MODULE=$GEN CDDA_CART_MODULE=$CART
step game-vga make test-game-vga
sha256sum runtime.kui boot.kui
cmp runtime.kui boot.kui && echo "boot.kui = runtime.kui"
ls -l runtime.kui
echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)"
echo done
