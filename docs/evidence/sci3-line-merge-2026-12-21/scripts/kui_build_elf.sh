#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The SCI3 line merge, proof g: K-UI built as docs/evidence/cdda-group-e-round-1/kui_build.sh builds it
# worktree WT exactly as tools/build_distribution_gui.sh --candidate builds it (the same make line, the bundle from
# tools/stage_distribution.py --gui-inputs, then tests/test_sci2_gui_link.py), from a clean build/, with build ID ID
# and KUI_CLEAN_HEAD=ID on the make command line (Makefile.dc's KUI_UPDATE_SOURCE_VERIFIED compares them), then
# packaged by tools/runtime_package.py with that ID; boot.kui a copy of runtime.kui. Extra make variables follow
# (GUI_ENTRY_ROOT=0 for check 2). The make log is kept as OUTDIR/make.log, the linked ELF as OUTDIR/kui-runtime.elf.
# usage: SCRATCH=<dir> kui_build.sh WT ID OUTDIR [VAR=VALUE...]
set -eo pipefail
WT=$(readlink -f "$1"); ID=$2; mkdir -p "$3"; O=$(readlink -f "$3"); shift 3
cd "$WT"
source .deps/kos/environ.sh
export TMPDIR=${SCRATCH:?set SCRATCH to a scratch directory}/tmp; mkdir -p "$TMPDIR"
D=build; rm -rf "${WT:?}/${D:?}"
bundle_dir=$(mktemp -d); trap 'rm -rf "${bundle_dir:?}"' EXIT
python3 tools/stage_distribution.py --gui-inputs "$bundle_dir"
make -j4 -f Makefile.dc build/kui-runtime.elf BUILD_ID="$ID" KUI_CLEAN_HEAD="$ID" \
    RUNTIME_MODULE_BUNDLE="$bundle_dir" \
    KUI_AVC_PREVIEWS=1 KUI_AVC_PIN_DIR="$bundle_dir" \
    NATIVE_STANDARD_MANIFEST=resources/updater-bindings/vga-standard.h \
    KUI_SMASH_LAUNCH_TIMING=1 KUI_GITHUB_NIGHTLY=0 KUI_UPDATE_REVIEW_FEED=0 "$@" > "$O/make.log" 2>&1
# (stops at the linked ELF: no test_sci2_gui_link run, no runtime.kui package, nothing delivered)
cp build/kui-runtime.elf "$O/kui-runtime.elf"; sha256sum "$O/kui-runtime.elf"
