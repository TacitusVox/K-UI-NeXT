#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# bash check.sh SOURCE_TREE PATH_TO_BLANK_STREAM.TXT [TREE_FOR_SOURCE_COMPARISON ...]
set -euo pipefail
D="$(cd "$(dirname "$0")" && pwd)"
S="$(realpath "$1")"; BLANK="$(realpath "$2")"; shift 2
F="$S/.deps/fatfs/source"
export ASAN_OPTIONS=detect_leaks=0
for tree in "$@"; do
  for p in src/loader/{toy_movie_iso_stage,toy_survey_stage,toy_suite_report_stage,toy_suite_report_write}.inc src/core/{toy_survey,toy_survey_fat,wce_probe_fat}.c include/kui/{toy_survey,toy_suite_report_wire,wce_probe}.h tools/toy_survey.py; do
    cmp "$S/$p" "$tree/$p"
  done
  echo "Identical survey sources and parser at $(git -C "$tree" rev-parse --short=12 HEAD)"
done
w="$(mktemp -d)"; trap 'rm -rf "$w"' EXIT
cd "$w"
sed 's/FF_USE_MKFS 0/FF_USE_MKFS 1/' "$S/config/ffconf.h" >format.h
# The stage reads three build labels supplied by this test. Production text stays unmodified.
cat >toy_survey_stage.inc <<'SHIM'
static const char *reader_tag;
static uint32_t leftover_clear_begin=0x8c800000, leftover_clear_end=0x8ce00000, leftover_clear_vb=2;
#define KUI_BUILD_ID reader_tag
#include_next "toy_survey_stage.inc"
#undef KUI_BUILD_ID
#define KUI_BUILD_ID "fixture"
SHIM
cc -std=c11 -O1 -g -Wall -Wextra -Werror -fno-pie -no-pie -fsanitize=address,undefined -fno-sanitize-recover=all \
    -include format.h -I. -I"$S/include" -I"$F" -I"$S/src/loader" -I"$S/tests" \
    -DKUI_STAGE_LEFTOVER_CLEAR=1 -DKUI_VMU_NATIVE_PERSISTENT_PROBE=1 "$D/check.c" "$S"/src/core/{toy_survey,toy_survey_fat,retail_image,hash,data}.c \
    "$F"/{ff,ffunicode}.c -o survey
./survey "$BLANK"
python3 "$D/verify.py" "$S/tools/toy_survey.py" "$BLANK"
