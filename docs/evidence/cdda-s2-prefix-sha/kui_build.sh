#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Fix S2, step 0 and check 1: the S2 spec's kui_build.sh (docs/evidence/cdda-s2-prefix-sha-spec/) with the build ID
# as an argument. K-UI built as tools/build_distribution_gui.sh --candidate, with build ID ID, in worktree WT (cleaned
# of build/ first, since the switch is a make variable and not a file the objects depend on), then packaged by
# tools/runtime_package.py with that ID. Extra make variables follow (KUI_CLEAN_HEAD=ID so that
# KUI_UPDATE_SOURCE_VERIFIED is 1 as in a build at the commit named ID; GUI_ZERO_TAIL_MARKS=0|1).
# BUNDLE: the bundle made by --gui-inputs in the clean merged base (50a47102); at commit 1 the shared files change the
# reader-inputs record, which commit 2 updates, so --gui-inputs refuses there.
# usage: SCRATCH=<dir> BUNDLE=<dir> kui_build.sh WT ID OUT.kui [VAR=VALUE...]
set -eo pipefail
WT=$(readlink -f "$1"); ID=$2; OUT=$(readlink -f "$3"); shift 3
cd "$WT"
source .deps/kos/environ.sh
export TMPDIR=${SCRATCH:?set SCRATCH to a scratch directory}/tmp; mkdir -p $TMPDIR
rm -rf build
make -j4 -f Makefile.dc build/kui-runtime.elf BUILD_ID=$ID \
    RUNTIME_MODULE_BUNDLE="${BUNDLE:?}" \
    NATIVE_STANDARD_MANIFEST=resources/updater-bindings/vga-standard.h \
    KUI_SMASH_LAUNCH_TIMING=1 KUI_GITHUB_NIGHTLY=0 KUI_UPDATE_REVIEW_FEED=0 "$@"
python3 tools/runtime_package.py build build/kui-runtime.elf "$OUT" --build-id $ID
cp build/kui-runtime.elf "${OUT%.kui}.elf"
sha256sum "$OUT"
