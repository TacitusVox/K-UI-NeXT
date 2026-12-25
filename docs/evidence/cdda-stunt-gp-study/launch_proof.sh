#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# K-UI's own launch check on Stunt GP and on the programs named after it, with today's source and with the proposed K-UI change
# (prototype.patch on a private copy; nothing in the checkout is touched). Then the reader's two rows through its own headers.
# usage: launch_proof.sh TREE LINES RECORD_PROOF MODULE.kui PROGRAM [OTHER_PROGRAM...]
#   ALL_PROGRAMS (optional, in the environment): more boot programs, one path each, that must get neither of the two rows
#   LINES: K-UI's make lines (build.sh writes OUT/lines.txt; games_retail.o's line is added here); RECORD_PROOF: built by build.sh
set -e
T=$(readlink -f "$1");L=$(readlink -f "$2");R=$(readlink -f "$3");M=$(readlink -f "$4");P=$(readlink -f "$5");shift 5
H=$(cd "$(dirname "$0")" && pwd);W=$(mktemp -d);trap 'rm -rf "${W:?}"' EXIT;cd "$T"
( source .deps/kos/environ.sh >/dev/null 2>&1; make -n -B -f Makefile.dc BUILD_ID=000000000000 build/dc/src/apps/games_retail.o ) > "$W/retail.txt" 2>/dev/null
sw() { grep -hE " (-c )?src/$1( |$)" "$W/retail.txt" "$L" | head -1 | tr ' ' '\n' | grep -E '^-D' | grep -v -e KUI_BUILD_ID -e CDDA_MANIFEST | tr '\n' ' '; }
python3 -I docs/evidence/cdda-s3-zero-tail-store-spec/make_fixture.py tests/test_games_native_cache.c "$W/test_games_native_cache.c"
OBJ=""
for s in vmu_native_program vmu_native_cache_seed vmu_native_resolution_cache vmu_native_discovery vmu_native_layout vmu_native_heap \
 vmu_native_exit vmu_native_patch native_sdk_sci_family vmu_native_discovery_pd109 vmu_native_discovery_pd107 native_scan_index hash data \
 $([ -f src/core/vmu_native_discovery_pd202.c ] && echo vmu_native_discovery_pd202);do # that one since 691b5806
  F=$(sw core/$s.c);test -n "$F" || { echo "no switches for $s" >&2;exit 5; }
  cc -std=c11 -O1 -w -fno-pie $F -I include -c src/core/$s.c -o "$W/$s.o";OBJ="$OBJ $W/$s.o"
done
RF=$(sw apps/games_retail.c | tr ' ' '\n' | grep -v KUI_SMASH_LAUNCH_TIMING | tr '\n' ' ')
echo "$RF" | grep -q KUI_NATIVE_LARGE_ROWS=1 || { echo "K-UI's line lacks KUI_NATIVE_LARGE_ROWS" >&2;exit 5; }
build() { cc -std=c11 -O1 -w -fno-pie -no-pie -Wl,--wrap=kui_sha256_update $RF -DRULE_BITS="${KUI_MASK:-0x37ff}u" "$@" \
  -I include -I "$W" -I tests "$H/launch_proof.c" $OBJ -o "$W/proof"; }
build;echo "== K-UI as it is";ASAN_OPTIONS=detect_leaks=0 "$W/proof" "$M" "$P" "$@"
# The proposed change: prototype.patch on a private copy of the files it names. Its record must be the one that record_proof makes.
# (Their neighbours come along, because a quoted include is looked for beside the file that names it.)
for f in $(sed -n 's#^+++ b/##p' "$H/prototype.patch") $(ls src/apps/games_native_*.inc include/kui/game_memory_fit.h include/kui/game_port_split.h);do
  mkdir -p "$W/ov/$(dirname "$f")";cp "$f" "$W/ov/$f";done
patch -s -p1 -d "$W/ov" < "$H/prototype.patch"
"$R" --row "$P" > "$W/row.inc"
python3 -I - "$W/ov/src/apps/games_native_large_rows.inc" "$W/row.inc" <<'P'
import sys
assert open(sys.argv[1]).read().count(open(sys.argv[2]).read())==1
P
cc -std=c11 -O1 -w -fno-pie -no-pie -Wl,--wrap=kui_sha256_update $RF -DRULE_BITS="${KUI_MASK:-0x37ff}u" \
  -I "$W/ov/include" -I include -I "$W" -I tests "$H/launch_proof.c" $OBJ -o "$W/proof"
echo "== K-UI with the proposed change";ASAN_OPTIONS=detect_leaks=0 "$W/proof" "$M" "$P" "$@"
echo "== the reader's two rows"
cc -std=c11 -O2 -Wall -Wextra -DKUI_NATIVE_STUNT_GP=1 -DKUI_NATIVE_R3_ROWS=1 -I "$W/ov/include" -I include "$H/rows.c" -o "$W/rows"
"$W/rows" "$P" "$(dirname "$P")/IP.BIN" $(for q in ${ALL_PROGRAMS:-};do i="$(dirname "$q")/IP.BIN";[ -f "$i" ] && [ "$q" != "$P" ] && echo "$q $i";done)
