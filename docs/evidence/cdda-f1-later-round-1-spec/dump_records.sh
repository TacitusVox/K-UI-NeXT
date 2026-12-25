#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds, round 1 spec: K-UI's records for the given programs (or all 426), written by the zero-tail
# harness (route426zt.c, from make_route426zt.py) compiled in K_TREE with the prototype's K-UI switches, as
# round 4's stage_replay.sh does: each READY record (1024 bytes and its 32-byte pin) to OUT_DIR/rec.N, the rows to
# OUT_DIR/rows.jsonl and the paths to OUT_DIR/paths.tsv (N counts the programs from 1). Records only; no program
# bytes are written.
# usage: B2_CORPUS=... dump_records.sh K_TREE MODULE.kui OUT_DIR [ID...]
set -e
E=$(cd "$(dirname "$0")" && pwd)
KT=$(readlink -f "$1"); MODULE=$(readlink -f "$2"); O=$(readlink -f "$3"); shift 3
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
python3 -I "$E/make_route426zt.py" "$E/../cdda-early-sdk-pd107-round-3/route426.c" "$W/zt.c"
python3 -I - "$W/zt.c" "$W/route426_dump.c" <<'PY'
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
KDEF="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_ZERO_TAIL_ALLOWED=1"
cc -std=c11 -O1 -g -w -fno-pie -no-pie -Wl,--wrap=kui_sha256_update $KDEF -I include -I "$W" -I tests \
  "$W/route426_dump.c" $SRC src/core/hash.c src/core/data.c -o "$W/route426_dump"
mkdir -p "$O"
python3 -I -c "
import sys;sys.path.insert(0,sys.argv[1]);import corpus
c=corpus.load();want=sys.argv[2:]
for i in sorted(c):
    if not want or c[i]['id'].split('-')[0] in want: print(c[i]['id']+'\t'+c[i]['path'])" "$E/../cdda-b2-study-2026-12-05" "$@" > "$O/paths.tsv"
cut -f2 "$O/paths.tsv" | DUMP_WIRE="$O/rec" xargs -d '\n' "$W/route426_dump" "$MODULE" > "$O/rows.jsonl"
echo "K tree $(git rev-parse --short=12 HEAD) [$KDEF]; module $(sha256sum < "$MODULE" | cut -c1-12); programs $(wc -l < "$O/paths.tsv")" >&2
