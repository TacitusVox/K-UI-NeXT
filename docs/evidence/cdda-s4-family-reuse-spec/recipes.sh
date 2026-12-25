#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# S4 spec (docs/cdda-s4-family-reuse-spec.md 4): which installed readers compile the stage's waiting route (the late
# route bind) and the two SDK family searches. Dry runs only (make -n -B): nothing is compiled. The recipes are the
# S1 spec's (docs/evidence/cdda-s1-zero-tail-cache-spec/recipes.sh): every build step of the source inventory of
# 11 December, the CD music reader's delivered recipe (fix A1's, label 75805fbde542) and the CART lease reader's
# (be05b52800ec). For every compile line it records whether -DKUI_NATIVE_LATE_ROUTE=1 is on it, which units compile
# src/core/native_sdk_sci_route.c (the structural discovery) and src/core/native_sdk_sci_family.c (the image-only
# finder), with their early-shape switches, and the stage units' route switches.
# usage: WT=<clean worktree> DRY=<scratch folder> recipes.sh
W=${WT:?set WT to a clean worktree}; D=${DRY:?set DRY to a scratch folder}; cd "$W" || exit 1
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
set +u; source .deps/kos/environ.sh >/dev/null 2>&1
SW="$(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt)"
TOYSW="TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1"
R1B="$TOYSW TOY_ROUTE_REBIND=1 TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1"
A1="TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1"
CART="TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_GD_STOP_PAGE=1 TOY_CART_LEASE=1"
TOY="PRIVATE_P2=1 LOADER_TRACE=1 DATA_PROBE=1 DATA_SCHEDULE_MODE=2 DATA_BUDGET_PROFILE=4 AD_FOLLOWUP_PROFILE=2 DATA_TUNING_PROFILE=1 STARTUP_IRQ_PROFILE=1 DATA_PIPELINE_PROFILE=2"
CE="KUI_RETAIL_CE_ASYNC_SLOTS=96 KUI_RETAIL_CE_MAP_RECORD=1 KUI_CE_VRAM_DMA=1 KUI_CE_SLOW_WINDOW=16 KUI_CE_SLOW_ADAPT=2 KUI_CE_POOL_KIB=0 KUI_CE_READAHEAD=0"
WCE="KUI_RETAIL_LOW_RESIDENT=0 KUI_RETAIL_STARTUP_TRACE=0 KUI_RETAIL_SONIC_STACK_TEST=0 KUI_GENERAL_SCI_RESUME_FIX=0 KUI_CE_SCI_RESUME_FIX=1 KUI_RETAIL_RETURN_TRACE=0 KUI_RETAIL_NATIVE_DISC_CHECK=0 KUI_RETAIL_NATIVE_DRIVE_STATE=0"
PHYS="KUI_RETAIL_LOW_RESIDENT=1 KUI_RETAIL_STARTUP_TRACE=0 KUI_RETAIL_SONIC_STACK_TEST=0 KUI_GENERAL_SCI_RESUME_FIX=1 KUI_RETAIL_NATIVE_DISC_CHECK=1 KUI_RETAIL_NATIVE_DRIVE_STATE=1"
B=s4spec00000
run() { name=$1; mod=$2; shift 2; out=$D/dry-$name.txt
  "$@" 2>&1 | sed -e :a -e '/\\$/N; s/\\\n//; ta' > $out; rc=${PIPESTATUS[0]}
  grep -E '(gcc|kos-cc|cc) .* -c [^ ]+\.(c|S)( |$)|(gcc|kos-cc) .* -E [^ ]*\.S( |$)| [^ ]+\.S -o ' $out > $out.cc
  n=$(wc -l < $out.cc); z=$(grep -c -- '-DKUI_NATIVE_LATE_ROUTE=1' $out.cc)
  echo "== $name [$mod] (make -n exit $rc): compile lines $n; with -DKUI_NATIVE_LATE_ROUTE=1: $z"
  grep -E ' -c src/core/native_sdk_sci_(route|family)\.c' $out.cc | while read -r line; do
    src=$(grep -oE ' -c [^ ]+' <<<"$line" | sed 's/^ -c //'); f=""
    for k in KUI_NATIVE_SCI_EARLY_LOOP KUI_NATIVE_SCI_EARLY_UNROLLED KUI_NATIVE_LATE_ROUTE; do
      v=$(grep -o -- "-D$k=[^ ]*" <<<"$line" | tail -1); [ -n "$v" ] && f="$f ${v#-D}"; done
    echo "    compiles $src:$f"; done | sort | uniq -c | sed 's/^ */  /'
  grep -E '(vmu_native_heap_probe_stage\.c|disc_vmu_stage\.c)' $out.cc | while read -r line; do
    f=""; for k in KUI_NATIVE_SDK_SCI_ROUTE KUI_NATIVE_SDK_SCI_STRUCTURAL KUI_NATIVE_LATE_ROUTE KUI_TOY_ROUTE_REBIND KUI_NATIVE_PHYSICAL_DISC KUI_TOY_CART_LEASE; do
      v=$(grep -o -- "-D$k=[^ ]*" <<<"$line" | tail -1); [ -n "$v" ] && f="$f ${v#-D}"; done
    src=$(grep -oE ' -c [^ ]+' <<<"$line" | head -1 | sed -E 's/^ -c //')
    echo "    stage unit $src:$f"; done | sort | uniq -c | sed 's/^ */  /'; }
run gui        'KUI/runtime.kui, KUI/boot.kui (make -k: the dry run cannot make the module bundle)' make -k -n -B -f Makefile.dc build/kui-runtime.elf BUILD_ID=000000000000 RUNTIME_MODULE_BUNDLE=/nonexistent NATIVE_STANDARD_MANIFEST=resources/updater-bindings/vga-standard.h KUI_SMASH_LAUNCH_TIMING=1 KUI_GITHUB_NIGHTLY=0 KUI_UPDATE_REVIEW_FEED=0
run diag       'kui-diagnostic.elf, KUI/tools.kui' make -n -B -f Makefile.dc build/kui-diagnostic.elf BUILD_ID=$B
run stage1     'boot CD stage1' make -n -B -f Makefile.dc stage1 BUILD_ID=$B
run probes     'probe.kui, image-probe.kui' make -n -B -f Makefile.dc build/loader/entry.elf build/loader/image_entry.elf BUILD_ID=$B
run ce-boot    'ce-boot.kui' make -n -B -f Makefile.dc build/retail-ce/entry.elf BUILD_ID=$B $CE
run ce-armada  'ce-cdda-armada.kui' make -n -B -f Makefile.armada-stream build/armada-ce-stream/entry.elf BUILD_ID=$B $WCE
run ce-worms   'ce-cdda-worms.kui' make -n -B -f Makefile.worms-stream build/worms-ce-stream/entry.elf BUILD_ID=$B $WCE
run ce-wwp     'ce-cdda-wwp.kui and 11 kernels' make -n -B -f Makefile.wwp-stream build/wwp-ce-stream/entry.elf BUILD_ID=$B $WCE
run ce-bam4    'ce-cdda-bam4.kui and 7 kernels' make -n -B -f Makefile.bam4-stream build/bam4-ce-stream/entry.elf BUILD_ID=$B $WCE
run ce-armada-all-on 'ce-armada-all-on.kui' make -n -B -f Makefile.armada-cdda-vmu build/armada-ce-cdda-vmu/entry.elf BUILD_ID=$B
run retail-boot 'retail-boot.kui (Standard)' make -n -B -f Makefile.vmu-native-vmu-lite-paced BUILD_ID=$B build/native-vmu-lite-paced-sci/retail-native-vmu-lite-paced.kui
run dual       'retail-native-dual.kui' make -n -B -f Makefile.vmu-native-background-compact KUI_NATIVE_BACKGROUND_MAP160=0 BUILD_ID=$B build/native-background-compact/retail-native-dual.kui
run dual-a1    'retail-native-dual-a1.kui' make -n -B -f Makefile.vmu-native-background-compact-a1 BUILD_ID=$B build/native-background-compact-a1/retail-native-dual.kui
run physical   'retail-physical.kui' make -n -B -f Makefile.dc retail-physical BUILD_ID=$B $PHYS
run zso        'zso-boot.kui' make -n -B -f Makefile.dc native-zso BUILD_ID=$B
run lzo        'lzo-boot.kui' make -n -B -f Makefile.dc native-lzo BUILD_ID=$B
run standalone 'retail-native-standalone.kui' make -n -B -f Makefile.native-standalone-general BUILD_ID=$B build/native-standalone-general/retail-native-standalone.kui
run disc       'native-disc.kui' make -n -B -f Makefile.disc-native BUILD_ID=$B all
run disc-vmu   'native-disc-vmu.kui' make -n -B -f Makefile.disc-vmu BUILD_ID=$B disc-vmu
run disc-vmu-a1 'native-disc-vmu-a1.kui' make -n -B -f Makefile.disc-vmu-a1 BUILD_ID=$B disc-vmu
run mdk2       'cdda-native-mdk2.kui, retail-cdda-mdk2.kui' make -n -B -f Makefile.mdk2_cdda BUILD=build/native-compat-mdk2 BUILD_ID=$B NATIVE_COMPAT=1 all
run toy-raw    'cdda-native-toy-raw.kui, cdda-toy-raw.kui' make -n -B -f Makefile.toy_pilot BUILD=build/native-compat-toy-raw BUILD_ID=$B NATIVE_COMPAT=1 $TOY all
run toy-cooked 'cdda-native-toy-cooked.kui, cdda-toy-cooked.kui' make -n -B -f Makefile.toy_pilot BUILD=build/native-compat-toy-cooked BUILD_ID=$B NATIVE_COMPAT=1 $TOY COOKED_DATA_PROFILE=1 all
run cdda-inventory 'retail-native-cdda.kui (the inventory recipe of 11 December)' make -n -B -f Makefile.vmu-native-toy-suite $SW $TOYSW BUILD_ID=$B BUILD=build/cdda build/cdda/retail-toy-test-105.kui
run cdda-a1    'retail-native-cdda.kui as delivered, 75805fbde542 (fix A1 recipe)' make -n -B -f Makefile.vmu-native-toy-suite $SW $R1B $A1 BUILD_ID=75805fbde542 BUILD=build/s4-a1 build/s4-a1/retail-toy-test-105.kui
run cart       'retail-native-cdda-cart.kui, be05b52800ec' make -n -B -f Makefile.vmu-native-toy-suite $SW $R1B $CART BUILD_ID=be05b52800ec BUILD=build/s4-cart build/s4-cart/retail-toy-test-105.kui
run smash-menu 'retail-smash-menu.kui' make -n -B -f Makefile.smash-menu-loader BUILD_ID=$B all
run smash-native-menu 'retail-smash-native-menu.kui' make -n -B -f Makefile.smash-native-menu BUILD_ID=$B all
run smash-swirl 'retail-smash-swirl.kui' make -n -B -f Makefile.smash-swirl-child BUILD_ID=$B all
run smash-vc2  'retail-smash-vc2.kui' make -n -B -f Makefile.smash-vc2-child BUILD_ID=$B all
echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)"
