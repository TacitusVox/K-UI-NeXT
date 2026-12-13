#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Early SDK round 1, check 1 (docs/cdda-early-sdk-spec.md 5): records over the 426 programs, read in place.
# The F-1 study's production harness (rows_gates.c, round-3 configuration, as the early-SDK study's rerun.sh
# built it), rule bits 1ff, the new reader's stage end, in four builds:
#   base     the sources at the base commit (BASE), the switch off
#   off      the sources at HEAD, the switch off
#   nobit    HEAD with KUI_NATIVE_EARLY_SDK and its discovery, no flag (a reader without bit 29)
#   on       the same, the flag KUI_VMU_NATIVE_RESOLUTION_EARLY_SDK beside the rule bits (bit 29)
# "on" writes each record to OUT/wires; old_decode (the codec built without KUI_NATIVE_EARLY_SDK) reads each.
# usage: check1.sh BUNDLE OUT BASE_WORKTREE STAGE_END   (OUT is a scratch folder outside the repository)
set -eu
G=${1:?bundle}; O=${2:?out}; BASEW=${3:?base worktree}; END=${4:?stage end}
R=/home/user/K-UI-NeXT; E=$R/docs/evidence/cdda-early-sdk-round-1; P=$R/docs/evidence/cdda-f1-study-2026-12-11/proto
mkdir -p $O/bin $O/wires
DEF="$(cat $R/docs/evidence/cdda-groups-b-d-after-e1/DEF.txt) -DKUI_NATIVE_LAYOUT_UNALIGNED_ALLOWED=1 -DBD_UNALIGNED=1 -DF1_ROWS=1"
SRC="src/core/vmu_native_resolution_cache.c src/core/vmu_native_heap.c src/core/vmu_native_program.c
 src/core/vmu_native_discovery.c src/core/vmu_native_runtime.c src/core/vmu_native_stage_placement.c
 src/core/hash.c src/core/data.c src/core/native_sdk_sci_family.c src/core/vmu_native_exit.c
 src/core/vmu_native_patch.c src/core/vmu_native_layout.c docs/evidence/cdda-groups-b-d-after-e1/stub.c"
ESDK="-DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1"
# The harness with the flag: one change, the flag ORed into the record call's rules.
sed 's/(F1_ROWS?UINT32_C(0x10000000):0u)/(F1_ROWS?UINT32_C(0x10000000):0u)|KUI_VMU_NATIVE_RESOLUTION_EARLY_SDK/' \
  $P/rows_gates.c > $O/bin/rows_gates_flag.c
grep -c KUI_VMU_NATIVE_RESOLUTION_EARLY_SDK $O/bin/rows_gates_flag.c
(cd $BASEW && cc -std=c11 -O2 -w $DEF -I include -I src/core $P/rows_gates.c $SRC -o $O/bin/base)
cd $R
cc -std=c11 -O2 -w $DEF -I include -I src/core $P/rows_gates.c $SRC src/core/vmu_native_discovery_pd109.c -o $O/bin/off
cc -std=c11 -O2 -w $DEF $ESDK -I include -I src/core $P/rows_gates.c $SRC src/core/vmu_native_discovery_pd109.c -o $O/bin/nobit
cc -std=c11 -O2 -w $DEF $ESDK -I include -I src/core -I $P $O/bin/rows_gates_flag.c $SRC src/core/vmu_native_discovery_pd109.c -o $O/bin/on
cc -std=c11 -O2 -w $DEF -I include -I src/core $E/old_decode.c src/core/vmu_native_heap.c src/core/vmu_native_program.c \
  src/core/vmu_native_discovery.c src/core/vmu_native_runtime.c src/core/vmu_native_stage_placement.c src/core/hash.c \
  src/core/data.c src/core/native_sdk_sci_family.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c \
  src/core/vmu_native_layout.c docs/evidence/cdda-groups-b-d-after-e1/stub.c -o $O/bin/old_decode
for b in base off nobit; do
  python3 -I $R/docs/evidence/cdda-groups-b-d-after-e1/run_all.py $R $G $O/bin/$b $O/$b.json 1ff $END
done
# "on" once more with the record written out, one program at a time (run_all.py passes no fifth argument).
python3 -I $R/docs/evidence/cdda-groups-b-d-after-e1/run_all.py $R $G $O/bin/on $O/on.json 1ff $END
python3 -I $E/check1_wires.py $R $G $O $END
python3 -I $E/check1_compare.py $R $O
