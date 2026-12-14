#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# A1 spec (docs/cdda-disc-check-a1-spec.md, 1): which installed readers' stages hook the exit entries
# (KUI_VMU_NATIVE_PERSISTENT_PROBE on the stage's compile) and whose low resident answers BIOS function 2
# (KUI_RETAIL_NATIVE_DISC_CHECK or KUI_NATIVE_SESSION_CONTROLS on the resident's compile, not KUI_RETAIL_CE).
# Dry runs only (make -n -B): nothing is compiled. Recipes: the source inventory's build steps
# (docs/evidence/source-inventory-2026-12-11.json) for the modules that open vmu_native_passive_stage.inc,
# plus round 3's CD music reader recipe and the CART lease reader's.
# usage: WT=<clean worktree> DRY=<scratch folder> recipes.sh
W=${WT:?set WT to a clean worktree}; cd "$W" || exit 1
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
SW="$(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt)"
TOY="TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1"
R3="TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1"
CART="TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_GD_STOP_PAGE=1 TOY_CART_LEASE=1"
D=${DRY:?set DRY to a scratch folder for the dry-run logs}
run() { name=$1; shift; out=$D/dry-$name.txt
  "$@" 2>&1 | sed -e :a -e '/\\$/N; s/\\\n//; ta' > $out; echo "== $name (make -n exit ${PIPESTATUS[0]})"
  for src in vmu_native_heap_probe_stage.c disc_vmu_stage.c vmu_native_passive.c vmu_native_background_resident.c \
             retail_resident.c retail_resident.S vmu_native_legacy_resident.c; do
    grep -E "(-c|-o [^ ]+) [^ ]*src/loader/$src( |$)|-c src/loader/$src" $out | while read -r line; do
      f=""; for k in KUI_VMU_NATIVE_PERSISTENT_PROBE KUI_RETAIL_NATIVE_DISC_CHECK KUI_NATIVE_SESSION_CONTROLS KUI_RETAIL_CE \
                     KUI_NATIVE_DUAL_READERS KUI_NATIVE_PHYSICAL_DISC KUI_SMASH_NATIVE_MENU KUI_VMU_NATIVE_BACKGROUND; do
        v=$(grep -o -- "-D$k=[^ ]*" <<<"$line" | tail -1); [ -n "$v" ] && f="$f ${v#-D}"; done
      o=$(grep -o -- "-o [^ ]*" <<<"$line" | tail -1)
      echo "  $src ${o#-o }:$f"; done; done; }
run cdda-r3   make -n -B -f Makefile.vmu-native-toy-suite $SW $TOY $R3 BUILD_ID=40a75f064390 BUILD=build/r3 build/r3/retail-toy-test-105.kui
run cart      make -n -B -f Makefile.vmu-native-toy-suite $SW $TOY $CART BUILD_ID=be05b52800ec BUILD=build/cart build/cart/retail-toy-test-105.kui
run dual      make -n -B -f Makefile.vmu-native-background-compact KUI_NATIVE_BACKGROUND_MAP160=0 BUILD_ID=a1spec00dual build/native-background-compact/retail-native-dual.kui
run dual-a1   make -n -B -f Makefile.vmu-native-background-compact-a1 BUILD_ID=a1spec000da1 build/native-background-compact-a1/retail-native-dual.kui
run retail-boot make -n -B -f Makefile.vmu-native-vmu-lite-paced BUILD_ID=a1spec000std build/native-vmu-lite-paced-sci/retail-native-vmu-lite-paced.kui
run disc-vmu  make -n -B -f Makefile.disc-vmu BUILD_ID=a1spec00dvmu disc-vmu
run disc-vmu-a1 make -n -B -f Makefile.disc-vmu-a1 BUILD_ID=a1spec0dvma1 disc-vmu
run smash-native-menu make -n -B -f Makefile.smash-native-menu BUILD_ID=a1spec0smash all
