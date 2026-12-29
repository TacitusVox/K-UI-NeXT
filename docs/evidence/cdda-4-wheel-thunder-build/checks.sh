#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# 4 Wheel Thunder's three K-UI commits on the two real programs (host check 2 of the page's section 5), and the objects
# with the switches out. BEFORE is a checkout of the tree before the three commits (6adfec95), with its toolchain
# (.deps). WORK is a scratch folder outside the repository, up to about 75 MB.
# usage: B2_CORPUS=... checks.sh BEFORE WORK
# REUSE=1: the first step already ran in WORK
set -e
E=$(cd "$(dirname "$0")" && pwd);T=$(cd "$E/../../.." && pwd);B=$(readlink -f "$1");mkdir -p "$2";W=$(readlink -f "$2")
G=${B2_CORPUS:?}/games;STUDY=$B/docs/evidence/cdda-4-wheel-thunder-study;R=$E/results;mkdir -p "$R"
[ -n "$REUSE" ] || BUILT=$T nice bash "$STUDY/run.sh" "$B" "$W" lines launch model bind route
for f in launch model bind route;do
  # the study's trial used rule number 10; this build uses 12. The number is printed in launch.txt only
  sed 's/layout rule 10,/layout rule 12,/' "$STUDY/outputs/$f.txt" | cmp -s - "$W/out/$f.txt" && echo "$f.txt: the study's answer" || echo "$f.txt: DIFFERENT"
done > "$R/real-programs.txt"
grep -h -E "record [0-9a-f]{16}" "$W/out/route.txt" | sort -u >> "$R/real-programs.txt" || true
cd "$T";X=$(grep -E " -c src/core/vmu_native_layout\.c " "$W/trial.log" | head -1 | tr ' ' '\n' | grep -E '^-DKUI_NATIVE' | tr '\n' ' ')
cc -std=c11 -O1 -w $X -Iinclude -Isrc/core "$E/rule_gate.c" src/core/vmu_native_layout.c src/core/vmu_native_discovery.c \
  src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c src/core/vmu_native_discovery_pd202.c \
  src/core/vmu_native_heap.c src/core/vmu_native_program.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c \
  src/core/hash.c src/core/data.c src/core/native_scan_index.c -o "$W/rule_gate"
{ echo "Europe";"$W/rule_gate" "$(ls "$G"/007-*/4WT.BIN)" 3629280;echo "US";"$W/rule_gate" "$(ls "$G"/008-*/4WT.BIN)" 3629088
  echo "Europe, the whole file";"$W/rule_gate" "$(ls "$G"/007-*/4WT.BIN)"; } > "$R/rule-gate.txt"
bash "$E/off_objects.sh" "$T" "$B" "$W/off" KUI_NATIVE_SHORT_START KUI_NATIVE_POOL_BUFFERS > "$R/objects.txt"
echo done
