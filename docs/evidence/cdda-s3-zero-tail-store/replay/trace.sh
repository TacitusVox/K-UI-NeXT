#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
set -euo pipefail
module="$(realpath "$1")/docs/evidence/cdda-s5-cached-route-bind/retail-native-cdda-713ffc33dbcf.kui"
cd real/s3
k=docs/evidence/kui-launch-prep-speed
EXTRA_DEF='-DKUI_NATIVE_SCAN_INDEX=1 -DKUI_NATIVE_GMCACHE_LIST=1 -DKUI_NATIVE_ZERO_TAIL_STORE=1'
source <(grep -E '^(SRC|DEF)=' "$k/kspeed_route.sh")
sed '1i#include <execinfo.h>\n#include <stdio.h>
s/if(index_.state==ATTACHED) build();/if(index_.state==ATTACHED) {void *frames[50]; int cnt=backtrace(frames,50); fprintf(stderr,"scan build bytes=%zu class=%u\\n",index_.bytes,set); for(int j=0;j<cnt;j++)fprintf(stderr,"%p\\n",(void*)((char*)frames[j]-1)); build();}/' src/core/native_scan_index.c >trace.c
cc -std=c11 -Og -g -fno-omit-frame-pointer -fno-optimize-sibling-calls -ffunction-sections -fdata-sections -Wl,--gc-sections -fno-pie -no-pie -Wl,--wrap=kui_sha256_update -Wl,--wrap=kui_native_scan_index_detach $DEF -Iinclude -I. -Itests -Isrc/core route.c $SRC trace.c src/core/hash.c src/core/data.c -o trace
grep -E '^(1399|1400|1232|1233|206|207)-' ../paths.tsv > tails.tsv
PRELOAD="$PWD/card" ./trace "$module" < tails.tsv >trace.jsonl 2>frames.txt
while read -r line; do
    if [[ $line == scan* ]]; then echo "$line"; else addr2line -f -p -s -e trace "$line"; fi
done < frames.txt >trace.txt
head -20 trace.txt
