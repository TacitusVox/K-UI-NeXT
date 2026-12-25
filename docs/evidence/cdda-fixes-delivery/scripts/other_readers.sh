#!/bin/bash
# builds each recipe in both trees, one after the other, with -j3 and the stored file's own label
O=$1; shift; R=$O/work; mkdir -p $R/keep
TOY="PRIVATE_P2=1 LOADER_TRACE=1 DATA_PROBE=1 DATA_SCHEDULE_MODE=2 DATA_BUDGET_PROFILE=4 AD_FOLLOWUP_PROFILE=2 DATA_TUNING_PROFILE=1 STARTUP_IRQ_PROFILE=1 DATA_PIPELINE_PROFILE=2"
b() { # name dir label makeargs
 local n=$1 d=$2 l=$3; shift 3
 [ -z "$ONLY" ] || [[ " $ONLY " == *" $n "* ]] || return 0
 for t in before after; do ( cd $O/$t; set +u; source .deps/kos/environ.sh >/dev/null 2>&1; export PATH=$PWD/.deps/sh-elf/bin:$PATH PYTHONDONTWRITEBYTECODE=1
  rm -rf "$d"; s=$SECONDS; make -B -j3 "$@" BUILD_ID=$l >$R/$n.$t.log 2>&1 </dev/null; rc=$?
  k=$R/keep/$t/$n; mkdir -p $k; find $d -maxdepth 2 \( -name '*entry.elf' -o -name '*.kui' -o -name 'stage.elf' -o -name 'kui-*.elf' -o -name 'bootstrap*.elf' -o -name '*v4*.elf' \) -exec cp {} $k/ \; 2>/dev/null
  find build -name '*.d' | xargs cat 2>/dev/null | tr ' \\' '\n\n' | grep -v ':$' | grep -E '^(src|include|tools)/' | sort -u >$k/deps.txt
  echo "$n $t rc=$rc $((SECONDS-s))s"; rm -rf build ); done; }
b probes build/loader d3c8472d8302 -f Makefile.dc build/loader/entry.elf build/loader/image_entry.elf
b disc build/disc-native 5032d31d211d -f Makefile.disc-native all
b disc-vmu build/disc-vmu 9e3295bcfaec -f Makefile.disc-vmu disc-vmu
b disc-vmu-a1 build/disc-vmu-a1 9e3295bcfaec -f Makefile.disc-vmu-a1 disc-vmu
b boot build/native-vmu-lite-paced-sci 9e3295bcfaec -f Makefile.vmu-native-vmu-lite-paced build/native-vmu-lite-paced-sci/retail-native-vmu-lite-paced.kui
b dual build/native-background-compact f8807cb16561 -f Makefile.vmu-native-background-compact build/native-background-compact/retail-native-dual.kui
b dual-a1 build/native-background-compact-a1 9e3295bcfaec -f Makefile.vmu-native-background-compact-a1 build/native-background-compact-a1/retail-native-dual.kui
b physical build/retail-physical f8807cb16561 -f Makefile.dc retail-physical
b zso build/retail-zso f8807cb16561 -f Makefile.dc native-zso
b lzo build/retail-lzo f8807cb16561 -f Makefile.dc native-lzo
b mdk2 build/native-compat-mdk2 f8807cb16561 -f Makefile.mdk2_cdda BUILD=build/native-compat-mdk2 NATIVE_COMPAT=1 all
b toy-raw build/native-compat-toy-raw f8807cb16561 -f Makefile.toy_pilot BUILD=build/native-compat-toy-raw NATIVE_COMPAT=1 $TOY all
b toy-cooked build/native-compat-toy-cooked f8807cb16561 -f Makefile.toy_pilot BUILD=build/native-compat-toy-cooked NATIVE_COMPAT=1 $TOY COOKED_DATA_PROFILE=1 all
b smash-menu build/smash-menu-loader cc81e63ca4d2 -f Makefile.smash-menu-loader SMASH_CARD_SESSION=1 SMASH_PHASE_DIAGNOSTIC=2 all
b smash-native build/smash-native-menu cc81e63ca4d2 -f Makefile.smash-native-menu SMASH_CARD_SESSION=1 SMASH_PHASE_DIAGNOSTIC=2 SMASH_NATIVE_GIN_ADOPT=1 all
b smash-vc2 build/smash-vc2-child cc81e63ca4d2 -f Makefile.smash-vc2-child SMASH_CARD_SESSION=1 all
b smash-swirl build/smash-swirl-child cc81e63ca4d2 -f Makefile.smash-swirl-child SMASH_CARD_SESSION=1 all
b tools-v4 build/boot5 f846ecf18e03 -f config/sci2-bootstrap.mk BOOT_VARIANT=v4 boot-image
echo ALLDONE
