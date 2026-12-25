#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Speed Devils Online's two K-UI commits on the US disc's two programs, and four neighbors (checks 3 and 5 of the page's
# section 9.7): the rule on its own, K-UI's whole launch check with the everyday reader before and after commit 2, the
# reader's own start checks on the record, and the objects with the switch out. BEFORE is a checkout of the tree at
# commit 1, with its toolchain (.deps). WORK is a new scratch folder outside the repository.
# usage: B2_CORPUS=<start-up bundle> LAUNCHER_FILES=<folder with sdo/ and lt/> checks.sh BEFORE WORK
set -e
E=$(cd "$(dirname "$0")" && pwd);T=$(cd "$E/../../.." && pwd);B=$(readlink -f "$1");mkdir -p "$2";W=$(readlink -f "$2")
G=$(readlink -f "${B2_CORPUS:?}")/games;LF=$(readlink -f "${LAUNCHER_FILES:?}");D=$T/docs/evidence;R=$E/results;mkdir -p "$R"
READER=$D/cdda-run-fix/retail-native-cdda-1897440c59f4.kui;STUDY=$D/cdda-speed-devils-online-study
clean() { sed -e "s#$LF#<launcher files>#g" -e "s#$G#<bundle>#g"; }
CORE="vmu_native_program vmu_native_cache_seed vmu_native_resolution_cache vmu_native_discovery vmu_native_layout vmu_native_heap vmu_native_exit vmu_native_patch native_sdk_sci_family vmu_native_discovery_pd109 vmu_native_discovery_pd107 vmu_native_discovery_pd202 hash data native_scan_index"
log() { ( cd "$1";source .deps/kos/environ.sh >/dev/null 2>&1
  nice make -n -B -f Makefile.dc BUILD_ID=000000000000 build/dc/src/apps/games_retail.o $(for s in $CORE;do echo build/dc/src/core/$s.o;done) ) 2>/dev/null; }
log "$B" > "$W/before.log";log "$T" > "$W/after.log"
# 1. the rule on its own: which bits it needs, and one changed bit in the program
X=$(grep -E " -c src/core/vmu_native_layout\.c " "$W/after.log" | head -1 | tr ' ' '\n' | grep -E '^-DKUI_NATIVE' | tr '\n' ' ');cd "$T"
cc -std=c11 -O1 -w $X -Iinclude -Isrc/core "$D/cdda-4-wheel-thunder-build/rule_gate.c" $(for s in $CORE;do case $s in *cache*|*sci_family) ;; *) echo src/core/$s.c;; esac;done) -o "$W/rule_gate"
{ echo "SDO.BIN";"$W/rule_gate" "$LF/sdo/SDO.BIN"; } > "$R/rule-gate.txt"
# 2. K-UI's launch check with the everyday reader's file, first and repeat launch, before and after commit 2
#    (route_paths.sh of an earlier round does not know the pd 2.02 source, so a copy gets it)
sed "s|^SRC=\"\$SRC |&src/core/vmu_native_discovery_pd202.c |" "$D/cdda-a1-direct-start/route_paths.sh" > "$W/route_paths.sh"
{ printf 'SDO-LAUNCHER\t%s\nSDO-GAME\t%s\nLT-GAME\t%s\n' "$LF/sdo/1ST_READ.BIN" "$LF/sdo/SDO.BIN" "$LF/lt/SPACERACE.BIN"
  for i in 629 859 1220;do printf '%s\t%s\n' $i "$(ls "$G"/$i-*/1ST_READ.BIN)";done; } > "$W/paths.tsv"
for t in before after;do
  tree=$T;[ $t = before ] && tree=$B
  REPO_TREE=$T KUI_MASK=0x37ff nice bash "$W/route_paths.sh" "$tree" "$W/$t.log" "$READER" "$R/route-$t.jsonl" "$W/paths.tsv"
done
python3 -I - "$R/route-before.jsonl" "$R/route-after.jsonl" > "$R/route.txt" <<'P'
import json, sys
a, b = ([json.loads(l) for l in open(f)] for f in sys.argv[1:3])
for x, y in zip(a, b):
    f, r = y['first'], y['repeat']
    print(y['id'], y['bytes'], 'bytes: before', x['first']['result'] + ', after', f['result'], '(%d proof)' % f['builds'],
          'then', r['result'], '(%d)' % r['builds'], 'record', f.get('record', '-')[:16], 'stored', y['card_files'], '|', '; '.join(f['lines']))
    print('   every field as before' if x == y else '   changed')
P
# 3. the record through the reader's own start checks (the F-1 rounds' stage_check.c, today's reader sources)
X=$(grep -E " -c src/apps/games_retail\.c " "$W/after.log" | head -1 | tr ' ' '\n' | grep -E '^-DKUI_NATIVE' | grep -v -e ZERO_TAIL_MARKS -e CDDA_MANIFEST | tr '\n' ' ')
cc -std=c11 -O1 -w $X -I include "$STUDY/trial_record.c" $(for s in $CORE;do echo src/core/$s.c;done) -o "$W/record"
F=$(for d in EXIT_RULE_FORMS HEAP_V201 EARLY_SDK PD107 PD107_RAM_END HEAP_RESTART DRIVER_RESTART ZERO_TAIL HEAP_RESTART_CALL EARLY_P2_FORM2 EARLY_P2_FORM3 LATE_ROUTE DISC_CHECK_PASS EXIT_J R3_ROWS;do echo -DKUI_NATIVE_$d=1;done)
cc -std=c11 -O1 -w -fno-pie -no-pie $F -I include -I . "$D/cdda-f1-later-round-1-spec/stage_check.c" \
  $(for s in $CORE vmu_native_stage_placement;do [ $s = native_scan_index ] || echo src/core/$s.c;done) -o "$W/stage_check"
for f in "$LF/sdo/1ST_READ.BIN" "$LF/sdo/SDO.BIN";do echo "== $f";"$W/record" "$f" 37ff "$W/rec"
  for end in 8CED6388 8CEE0000;do "$W/stage_check" "$f" "$W/rec" 8C00F300 $end;done;done | clean > "$R/stage-check.txt"
# 4. the objects with the switch out are those of commit 1
bash "$D/cdda-4-wheel-thunder-build/off_objects.sh" "$T" "$B" "$W/off" KUI_NATIVE_SWAP_ROOT > "$R/objects.txt"
echo done
