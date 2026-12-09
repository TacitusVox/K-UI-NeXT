#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Groups B and D after E1 (docs/cdda-groups-b-d-after-e1-study.md): build the study's host tools.
# Run from the repository root. Builds into OUT (a scratch folder), never into the repository.
#   g2_prod      bd_gates2 from the production sources (K-UI 2ef39f4e2f3c's src/core)
#   g2_<variant> bd_gates2 from make_bd_proto.py's copies with the variant's switches (none of them: today's
#                decisions unless the rule bits ask for g, h, i or j)
#   bd_exit_why, island_at, island_at_any: the diagnosis tools
#   size/*.o     the room estimates, compiled alone with the reader's compiler and flags
# usage: bash docs/evidence/cdda-groups-b-d-after-e1/build.sh OUT
set -e
E=docs/evidence/cdda-groups-b-d-after-e1; O=${1:?usage: build.sh OUT}; mkdir -p $O/proto $O/size
DEF=$(cat $E/DEF.txt)
python3 -I $E/make_bd_proto.py "$(pwd)" $O/proto
COMMON="src/core/vmu_native_program.c src/core/vmu_native_discovery.c src/core/vmu_native_runtime.c
 src/core/vmu_native_stage_placement.c src/core/hash.c src/core/data.c src/core/vmu_native_resolution_cache.c
 src/core/vmu_native_heap.c src/core/native_sdk_sci_family.c"
cc -std=c11 -O2 -w $DEF -I include -I src/core $E/bd_gates2.c $COMMON src/core/vmu_native_exit.c \
  src/core/vmu_native_patch.c src/core/vmu_native_layout.c $E/stub.c -o $O/g2_prod
while read name flags; do
  cc -std=c11 -O2 -w $DEF $flags -I $O/proto/include -I include -I src/core $E/bd_gates2.c $COMMON \
    $O/proto/vmu_native_exit.c $O/proto/vmu_native_patch.c $O/proto/vmu_native_layout.c -o $O/g2_$name
done <<'VARIANTS'
none
cen -DPROTO_CENSUS_ISLANDS=1
cenff -DPROTO_CENSUS_ISLANDS=1 -DPROTO_ISLAND_FFFF=1
d3 -DPROTO_D3=1
d34 -DPROTO_D3=1 -DPROTO_D4=1
gclose -DPROTO_G_CLOSURE=1
tight -DPROTO_RESTART_TIGHT=1
all -DPROTO_CENSUS_ISLANDS=1 -DPROTO_ISLAND_FFFF=1 -DPROTO_D3=1 -DPROTO_D4=1
spec -DPROTO_RESTART_TIGHT=1 -DPROTO_CENSUS_ISLANDS=1 -DPROTO_ISLAND_FFFF=1 -DPROTO_D3=1 -DPROTO_D4=1
VARIANTS
WHY="src/core/vmu_native_program.c src/core/vmu_native_discovery.c src/core/vmu_native_runtime.c
 src/core/vmu_native_stage_placement.c src/core/hash.c src/core/data.c src/core/vmu_native_resolution_cache.c
 src/core/vmu_native_patch.c src/core/vmu_native_heap.c src/core/native_sdk_sci_family.c src/core/vmu_native_layout.c"
cc -std=c11 -O2 -w $DEF -I include -I src/core $E/bd_exit_why.c $WHY -o $O/bd_exit_why
cc -std=c11 -O2 -w $DEF -I $O/proto/include -I include -I src/core $E/island_at.c $O/proto/vmu_native_patch.c \
  -o $O/island_at
cc -std=c11 -O2 -w $DEF -DPROTO_ALIGN_ANY=1 -I $O/proto/include -I include -I src/core $E/island_at.c \
  $O/proto/vmu_native_patch.c -o $O/island_at_any
# Room: the reader's compiler (KOS sh-elf-gcc) and the reader's code-size flags, one function at a time.
export PATH=$(pwd)/.deps/sh-elf/bin:$PATH
F="-std=c11 -Os -m4-single -ml -mdiv=call-div1 -mfixed-range=fr0-fr15,fpul-fpul -ffreestanding -fno-builtin
 -fno-stack-protector -fno-pic -ffunction-sections -fdata-sections -fno-jump-tables -DKUI_RETAIL_FAST_IO=1
 -DKUI_NATIVE_EXIT_RULE_FORMS=1 -Isrc/loader -Isrc/core"
sh-elf-gcc $F -Iinclude -c $E/size/shape.c -o $O/size/shape-prod.o
sh-elf-gcc $F -I$O/proto/include -Iinclude -c $E/size/shape.c -o $O/size/shape-proto.o
sh-elf-gcc $F -Iinclude -c $E/size/prearm.c -o $O/size/prearm-prod.o
sh-elf-gcc $F -DGENERAL -I$O/proto/include -Iinclude -c $E/size/prearm.c -o $O/size/prearm-gen.o
sh-elf-gcc $F -Iinclude -c src/core/vmu_native_layout.c -o $O/size/layout-prod.o
sh-elf-gcc $F -DKUI_NATIVE_LAYOUT_RULES=1 -I$O/proto/include -Iinclude -c $O/proto/vmu_native_layout.c \
  -o $O/size/layout-nod3.o
sh-elf-gcc $F -DKUI_NATIVE_LAYOUT_RULES=1 -DPROTO_D3=1 -I$O/proto/include -Iinclude -c $O/proto/vmu_native_layout.c \
  -o $O/size/layout-d3.o
sh-elf-gcc --version | head -1
echo built
