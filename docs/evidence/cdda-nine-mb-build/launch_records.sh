#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# K-UI's reviewed launch records (src/apps/games_native_large_rows.inc), all eight, made by tools/native_large_rows.sh
# of this tree from two reader files (reader M here, reader "rows" for the direct tail) and the eight programs, read in
# place. Reader M's four are the first four; the others are Stunt GP (E), Incoming (E, US) and L.O.L.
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
  "$(ls "$T"/docs/evidence/cdda-rows-build/retail-native-cdda-rows-*.kui)" \
  "$G"/{1230-6107181-STAR-GLADIATOR-2,1231-T1204M-STAR-GLADIATOR-2,891-T1207N-PLASMA-SWORD,890-T7005D-50-PLASMA-SWORD}/1ST_READ.BIN \
  "$G"/{1252-T22904D-50-STUNT-GP,581-T40701D-50-INCOMING,582-T12503N-INCOMING}/1ST_READ.BIN "$G/662-T2106M-L-O-L/101.BIN"
