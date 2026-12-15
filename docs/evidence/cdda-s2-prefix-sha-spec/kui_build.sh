#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# S2/S3 specs, step 0: K-UI built as tools/build_distribution_gui.sh --candidate, with the build ID 24e67e824a4c, in
# worktree $1, then packaged by tools/runtime_package.py with that ID. Extra make variables follow: the step passes
# KUI_CLEAN_HEAD=24e67e824a4c, so that KUI_UPDATE_SOURCE_VERIFIED is 1 as in the delivered build (Makefile.dc sets it
# only when the checkout is clean and its HEAD is the build ID), and the switches (GUI_ZERO_TAIL_MARKS,
# GUI_ZERO_TAIL_STORE).
# usage: SCRATCH=<dir> [BUNDLE=<dir>] kui_build.sh WT [VAR=VALUE...]
set -eo pipefail
cd "$1"; shift
source .deps/kos/environ.sh
export TMPDIR=${SCRATCH:?set SCRATCH to a scratch directory}/tmp; mkdir -p $TMPDIR
# BUNDLE: a bundle made by --gui-inputs from the clean tree at 04cab01c (the prototype's shared files change the
# reader-inputs record, which the build's own record commit updates; the bundle's bytes do not depend on them).
if [ -n "$BUNDLE" ]; then bundle_dir=$BUNDLE; else
bundle_dir=$(mktemp -d); trap 'rm -rf "$bundle_dir"' EXIT
python3 tools/stage_distribution.py --gui-inputs "$bundle_dir"; fi
make -j4 -f Makefile.dc build/kui-runtime.elf BUILD_ID=24e67e824a4c \
    RUNTIME_MODULE_BUNDLE="$bundle_dir" \
    NATIVE_STANDARD_MANIFEST=resources/updater-bindings/vga-standard.h \
    KUI_SMASH_LAUNCH_TIMING=1 KUI_GITHUB_NIGHTLY=0 KUI_UPDATE_REVIEW_FEED=0 "$@"
python3 tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id 24e67e824a4c
sha256sum runtime.kui
