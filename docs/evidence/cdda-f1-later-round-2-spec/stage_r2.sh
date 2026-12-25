#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds, round 2 spec: what the reader's stage does with K-UI's records for the named programs, as round 1's
# stage_check.sh runs it (its dump_records.sh patch and its stage_check.c), with one change: both harnesses take the
# programs on their standard input, from feed426.py and catfile.py (python3 -I), never by path. K-UI's harness is
# compiled in K_TREE with games_retail.o's switches and EXTRA_DEF and run with MODULE's word; the stage check in
# R_TREE with round 1's build_stage_check.sh switches and ZT=1 (KUI_NATIVE_ZERO_TAIL). Each ID comes with the stack
# pointer the start-up model gives at its first heap call; STAGE_END is the stage's end the pool is placed against.
# Prints flags and addresses only, never program bytes.
# usage: B2_CORPUS=... [EXTRA_DEF=...] stage_r2.sh K_TREE R_TREE MODULE.kui STAGE_END ID:SP...
set -e
E=$(cd "$(dirname "$0")" && pwd); R1=$E/../cdda-f1-later-round-1-spec; R3=$E/../cdda-early-sdk-pd107-round-3
KT=$(readlink -f "$1"); RT=$(readlink -f "$2"); MODULE=$(readlink -f "$3"); END=$4; shift 4
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
ids=(); sps=(); for a in "$@"; do ids+=("${a%%:*}"); sps+=("${a##*:}"); done
python3 -I "$R1/make_route426zt.py" "$R3/route426.c" "$W/route426zt.c"
python3 -I "$E/make_route426r2.py" "$W/route426zt.c" "$W/route426r2.c"
python3 -I - "$W/route426r2.c" "$W/route426_dump.c" <<'PY'
import sys
s = open(sys.argv[1]).read()
old = '            printf(",\\"stored\\":%s",pending?"true":"false");'
assert s.count(old) == 1
s = s.replace(old, '''            if(seeded && getenv("DUMP_WIRE")) {
                char name[600];snprintf(name,sizeof(name),"%s.%d",getenv("DUMP_WIRE"),dump_n);
                FILE *o=fopen(name,"wb");fwrite(wire,1,1024u,o);fwrite(pin,1,32u,o);fclose(o);
            }
''' + old)
old = '        allocator_clear();rule_module(boot,(size_t)length,true,published);'
assert s.count(old) == 1
s = s.replace(old, '        dump_n++;\n' + old)
s = s.replace('#include "test_games_native_cache.c"', '#include "test_games_native_cache.c"\nstatic int dump_n;', 1)
open(sys.argv[2], 'w').write(s)
PY
cd "$KT"
python3 -I - tests/test_games_native_cache.c "$W/test_games_native_cache.c" <<'PY'
import sys
s = open(sys.argv[1]).read()
head = ("    bool *proof,uint32_t *layout_rule,bool heap_v201) {\n    io.allocator_seen=heap_v201;\n")
assert s.count(head) == 1
s = s.replace(head, head + "    if(!io.authored_resolution) {++io.builds;return kui_vmu_native_resolution_cache_build_heap(image,bytes,"
              "address,wire,wire_bytes,out,marks,rules,proof,layout_rule,heap_v201);}\n")
open(sys.argv[2], 'w').write(s)
PY
SRC="src/core/vmu_native_program.c src/core/vmu_native_cache_seed.c src/core/vmu_native_resolution_cache.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c"
DEF="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1 ${EXTRA_DEF:-}"
cc -std=c11 -O1 -g -w -fno-pie -no-pie -Wl,--wrap=kui_sha256_update $DEF -I include -I "$W" -I tests \
  "$W/route426_dump.c" $SRC src/core/hash.c src/core/data.c -o "$W/route426_dump"
echo "K tree $KT; module $(sha256sum < "$MODULE" | cut -c1-64); switches: $DEF" >&2
python3 -I -c "
import sys;sys.path.insert(0,sys.argv[1]);import corpus
c=corpus.load();want=sys.argv[2:]
for i in sorted(c):
    if c[i]['id'].split('-')[0] in want: print(c[i]['id']+'\t'+c[i]['path'])" "$E/../cdda-b2-study-2026-12-05" "${ids[@]}" > "$W/paths.tsv"
cut -f2 "$W/paths.tsv" | python3 -I "$E/feed426.py" | DUMP_WIRE="$W/rec" "$W/route426_dump" "$MODULE" > "$W/rows.jsonl"
python3 -I "$E/make_stage_check_r2.py" "$R1/stage_check.c" "$W/stage_check.c"
RDEF="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_RAM_END=1 -DKUI_NATIVE_HEAP_RESTART=1 -DKUI_NATIVE_DRIVER_RESTART=1 -DKUI_NATIVE_ZERO_TAIL=1"
RSRC="src/core/vmu_native_program.c src/core/vmu_native_cache_seed.c src/core/vmu_native_resolution_cache.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c src/core/vmu_native_stage_placement.c"
cd "$RT"
cc -std=c11 -O1 -g -w -fno-pie -no-pie $RDEF -I include -I . "$W/stage_check.c" $RSRC src/core/hash.c src/core/data.c -o "$W/stage_check"
echo "R tree $RT [$RDEF]; stage end $END" >&2
n=0
while IFS="$(printf '\t')" read -r id path; do
    n=$((n+1)); sp=0
    for k in "${!ids[@]}"; do [ "${ids[$k]}" = "${id%%-*}" ] && sp=${sps[$k]}; done
    printf '%s K-UI %s; stage ' "${id%%-*}" "$(sed -n ${n}p "$W/rows.jsonl" | python3 -I -c 'import json,sys;r=json.load(sys.stdin);print(r["result"])')"
    if [ -f "$W/rec.$n" ]; then python3 -I "$E/catfile.py" "$path" | "$W/stage_check" - "$W/rec.$n" "$sp" "$END" || true
    else echo "no record"; fi
done < "$W/paths.tsv"
