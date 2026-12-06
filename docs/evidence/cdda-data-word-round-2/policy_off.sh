#!/bin/bash
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
R=/tmp/claude-0/-home-user-K-UI-NeXT/ab916df9-0d73-5544-8f98-7ed71687a0dd/scratchpad/b2r2; L=$R/logs
step() { name=$1; shift; "$@" > $L/$name.log 2>&1; rc=$?; [ $rc = 0 ] && echo "ok   $name" || echo "FAIL $name (exit $rc)"; }
cd $R/wtX
step X-dual-installed make -f Makefile.vmu-native-background-compact KUI_NATIVE_BACKGROUND_MAP160=0 BUILD_ID=f8807cb16561 BUILD=build/cmp-installed build/cmp-installed/retail-native-dual.kui
step X-dual-t84 make -f Makefile.vmu-native-background-compact BUILD_ID=4abc63b0cc58 BUILD=build/cmp-t84 build/cmp-t84/retail-native-dual.kui
step X-physical bash -c 'source .deps/kos/environ.sh; make -f Makefile.dc retail-physical BUILD_ID=f8807cb16561 KUI_RETAIL_LOW_RESIDENT=1 KUI_RETAIL_STARTUP_TRACE=0 KUI_RETAIL_SONIC_STACK_TEST=0 KUI_GENERAL_SCI_RESUME_FIX=1 KUI_RETAIL_NATIVE_DISC_CHECK=1 KUI_RETAIL_NATIVE_DRIVE_STATE=1'
sha256sum build/cmp-installed/retail-native-dual.kui build/cmp-t84/retail-native-dual.kui $(find build -name retail-physical.kui) | tee $L/X-readers.sha256 | sed 's/^/X /'
echo done
