#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
set -eu -o pipefail
module="$(realpath "$1")/docs/evidence/cdda-s5-cached-route-bind/retail-native-cdda-713ffc33dbcf.kui"
cd base
EXTRA_DEF='-DKUI_NATIVE_SCAN_INDEX=1 -DKUI_NATIVE_GMCACHE_LIST=1'
source <(grep -E '^(SRC|DEF)=' docs/evidence/kui-launch-prep-speed/kspeed_route.sh)
sed '/rule_module(boot,(size_t)length,true,published);/a\        if(!kui_native_heap_tail_supported(m+64,n-64)||kui_native_heap_tail_supported(before,sizeof(before)))return 4;\n        memcpy(before+0x170,m+64+0x170,16);package.info.crc32=kui_crc32(0,before,sizeof(before));' route.c > tail.c
cc -std=c11 -O1 -ffunction-sections -fdata-sections -Wl,--gc-sections -fno-pie -no-pie -Wl,--wrap=kui_sha256_update -Wl,--wrap=kui_native_scan_index_detach $DEF -Iinclude -I. -Itests tail.c $SRC src/core/native_scan_index.c src/core/hash.c src/core/data.c -o tail
grep '^833-' ../paths.tsv | ./tail "$module" >tail.jsonl
python3 -I - <<'PY'
import json
row = json.load(open('tail.jsonl'))
real = next(i for i in map(json.loads,open('../real/results/base-two.jsonl')) if i['id']==row['id'])
assert row['first']['result']=='READY' and row['repeat']['hit']
assert row['first']['record']==real['first']['record']
print('PASS 833, the heap tail capability alone with recomputed module CRC restores the packaged result and matching record in the K2 fixture.')
PY
