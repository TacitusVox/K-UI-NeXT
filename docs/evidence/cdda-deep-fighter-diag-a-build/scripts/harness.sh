#!/bin/bash
# Build and run tests/test_native_stop_step.c by hand (both sanitizer modes) with the standalone's resident flags
# minus MAP128 and MANIFEST_SLOTS=128. usage: harness.sh TREE OUT [extra cc args]
T=$1; O=$2; shift 2; mkdir -p $O; cd $T || exit 1
SF="-DKUI_ON_CONSOLE=1 -DKUI_GENERAL_SCI_RESUME_FIX=1 -DKUI_NATIVE_COOP_PUMP=1 -DKUI_NATIVE_IRQ_REARM=1 -DKUI_NATIVE_LOADER_TIMELINE=1 -DKUI_NATIVE_READER_DIAGNOSTIC=1 -DKUI_NATIVE_REQUEST_TIMING=1 -DKUI_NATIVE_SDK_SCI_ROUTE=1 -DKUI_NATIVE_SDK_SCI_STRUCTURAL=1 -DKUI_NATIVE_STANDALONE_READER=1 -DKUI_NATIVE_STANDALONE_STRUCTURAL=1 -DKUI_NATIVE_STOP_STEP=1 -DKUI_NATIVE_STREAM_REPORT=1 -DKUI_RETAIL_ASYNC=1 -DKUI_RETAIL_FAST_IO=1 -DKUI_RETAIL_GD_ASYNC=1 -DKUI_RETAIL_LOW_RESIDENT=1 -DKUI_RETAIL_NATIVE_DISC_CHECK=1 -DKUI_RETAIL_NATIVE_DISC_HEADER=1 -DKUI_RETAIL_NATIVE_DRIVE_STATE=1 -DKUI_RETAIL_NATIVE_HYBRID=1 -DKUI_RETAIL_TRANSPORT=1 -DKUI_SCI_SD_NO_BLOCK=1"
for mode in ubsan asan; do
  if [ $mode = ubsan ]; then san=undefined; x=; else san=address,undefined; x=-DKUI_STANDALONE_DEMAND_ASAN=1; fi
  cc -std=c11 -O1 -g -Wall -Wextra -Werror -fno-omit-frame-pointer -fno-pie -no-pie -fno-sanitize-recover=all -ffunction-sections -fdata-sections -Iinclude -Isrc/loader -Itests -fsanitize=$san $x -DKUI_RETAIL_ASYNC_TEST=1 -DKUI_SCI_STREAM_TEST=1 $SF "$@" tests/test_native_stop_step.c src/loader/retail_async.c src/loader/sci_stream.c src/core/retail_cursor.c src/core/retail_image.c src/core/retail_gd.c -Wl,--gc-sections -o $O/ss-$mode || { echo "$mode: BUILD FAILED"; continue; }
  ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 $O/ss-$mode > $O/ss-$mode.txt 2>&1; rc=$?
  echo "$mode: exit $rc: $(tail -1 $O/ss-$mode.txt)"
done
