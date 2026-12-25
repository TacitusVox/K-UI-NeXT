#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# K-UI's reviewed launch records for reader M's four discs (src/apps/games_native_large_rows.inc), made by
# tools/native_large_rows.sh of this tree from the reader file here and the four programs, read in place. After a merge
# that changes that tool, run it again and commit its output.
# usage: B2_CORPUS=DIR bash launch_records.sh WORK > WORK/rows.inc (then copy it over the table)
#   DIR: the folder that holds games/. WORK: a folder outside the tree; it gets K-UI's make -n log. The tool's own
#   lines go to stderr.
set -eo pipefail
E=$(cd "$(dirname "$0")" && pwd); T=$(git -C "$E" rev-parse --show-toplevel); G=${B2_CORPUS:?}/games
mkdir -p "${1:?usage: launch_records.sh WORK}"; W=$(readlink -f "$1"); cd "$T"
( source .deps/kos/environ.sh >/dev/null 2>&1 || true; export PATH=$T/.deps/sh-elf/bin:$PATH
  make -n -B -f Makefile.dc BUILD_ID=000000000000 KUI_AVC_PREVIEWS=0 KUI_SMASH_LAUNCH_TIMING=1 KUI_GITHUB_NIGHTLY=0 \
    KUI_UPDATE_REVIEW_FEED=0 NATIVE_STANDARD_MANIFEST=resources/updater-bindings/vga-standard.h \
    build/dc/src/core/{vmu_native_program,vmu_native_cache_seed,vmu_native_resolution_cache,vmu_native_discovery,vmu_native_layout,vmu_native_heap,vmu_native_exit,vmu_native_patch,native_sdk_sci_family,vmu_native_discovery_pd109,vmu_native_discovery_pd107,vmu_native_discovery_pd202,native_scan_index,hash,data,vmu_native_stage_placement,retail_image}.o \
    build/dc/src/apps/games_retail.o ) > "$W/kui-n.log"
bash tools/native_large_rows.sh "$W/kui-n.log" "$(ls "$E"/retail-native-cdda-m-*.kui)" \
  "$G"/{1230-6107181-STAR-GLADIATOR-2,1231-T1204M-STAR-GLADIATOR-2,891-T1207N-PLASMA-SWORD,890-T7005D-50-PLASMA-SWORD}/1ST_READ.BIN
