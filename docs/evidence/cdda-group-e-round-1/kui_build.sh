#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# CD music group E round 1 (docs/cdda-group-e-round-1-spec.md 5, checks 1, 2 and 8; the build): K-UI built in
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
LC_ALL=C python3 -B tests/test_sci2_gui_link.py > "$O/sci2-gui-link.log" 2>&1
python3 tools/runtime_package.py build build/kui-runtime.elf "$O/runtime.kui" --build-id "$ID" > "$O/package.log" 2>&1
cp "$O/runtime.kui" "$O/boot.kui"; cp build/kui-runtime.elf "$O/kui-runtime.elf"
cmp "$O/runtime.kui" "$O/boot.kui" && echo "boot.kui = runtime.kui"
python3 tools/runtime_package.py verify "$O/runtime.kui"
sha256sum "$O/runtime.kui"; stat -c '%s bytes' "$O/runtime.kui"
