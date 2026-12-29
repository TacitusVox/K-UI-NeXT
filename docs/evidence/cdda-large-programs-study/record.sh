#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Builds record.c from a checkout's own sources, each with the KUI_ switches of K-UI's make line, and runs it.
# usage: B2_CORPUS=... record.sh TREE OUTDIR "ID CUT" ...      e.g. "1098 6" "662 0"
set -e
T=$(readlink -f "$1");O=$(mkdir -p "$2" && readlink -f "$2");H=$(cd "$(dirname "$0")" && pwd);shift 2;cd "$T"
SRC="vmu_native_program vmu_native_cache_seed vmu_native_discovery vmu_native_layout vmu_native_heap vmu_native_exit vmu_native_patch native_sdk_sci_family vmu_native_discovery_pd109 vmu_native_discovery_pd107 hash data native_scan_index"
[ ! -f src/core/vmu_native_discovery_pd202.c ] || SRC="$SRC vmu_native_discovery_pd202"   # newer lines have it
if [ ! -x "$O/record" ] || [ "$H/record.c" -nt "$O/record" ]; then
( source .deps/kos/environ.sh >/dev/null 2>&1; make -n -B -f Makefile.dc BUILD_ID=000000000000 $(for s in $SRC vmu_native_resolution_cache;do echo build/dc/src/core/$s.o;done) ) > "$O/lines.txt" 2>/dev/null
sw() { grep -E " -c src/core/$1\.c " "$O/lines.txt" | head -1 | tr ' ' '\n' | grep -E '^-DKUI_' | grep -v KUI_BUILD_ID | tr '\n' ' '; }
for s in $SRC;do cc -std=c11 -O1 -w $(sw $s) -I include -c src/core/$s.c -o "$O/$s.o";done
cc -std=c11 -O1 -w $(sw vmu_native_resolution_cache) -I include -I src/core "$H/record.c" $(for s in $SRC;do echo "$O/$s.o";done) -o "$O/record"
fi
for a in "$@"; do set -- $a
  python3 -I -c "
import os,sys
r=os.environ['B2_CORPUS']+'/games/';d=[x for x in os.listdir(r) if x.split('-')[0]==sys.argv[1]][0]
b=open(r+d+'/IP.BIN','rb').read()[0x60:0x70].decode('latin1').strip();print('%s\t%s%s/%s\t%s'%(d,r,d,b,sys.argv[2]))" $1 $2
done | "$O/record" 37ff
