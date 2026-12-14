#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1b (option C) study: K-UI's launch check over the given programs (or all 426), read in
# place: round 1's zero-tail route harness (cdda-f1-later-round-1-spec/route426zt.sh, make_route426zt.py on pd 1.07
# round 3's route426.c), compiled in TREE with games_retail.o's switches plus EXTRA_DEF, run with MODULE's word.
# DEBUG=1: the builder fixture also prints each record it builds to OUT.debug (make_route_debug.py).
# SDP=1: the builder fixture's reader module also carries the SDK proof record (KUISDP01, version 1, extended 1)
#   at payload 0x1f0, as the delivered CD music readers do (005d600b1889 at file 0x230); without it every
#   extended record (MDK2's) reads READER_TOO_OLD in the harness only.
# DUMP=dir: each READY record (1024 bytes and its 32-byte pin) to dir/rec.N, as round 1's dump_records.sh.
# usage: B2_CORPUS=... [EXTRA_DEF=...] [DEBUG=1] [DUMP=dir] route_run.sh TREE MODULE.kui OUT.jsonl [ID...]
set -e
TREE=$(readlink -f "$1"); MODULE=$(readlink -f "$2"); OUT=$(readlink -f "$3"); shift 3
H=$(cd "$(dirname "$0")" && pwd); R=$(git -C "$H" rev-parse --show-toplevel); EV=$R/docs/evidence
WP=$(mktemp -d); WN=w; W="$WP/$WN"; mkdir "$W"; trap 'rm -rf "${WP:?}/${WN:?}"; rmdir "${WP:?}"' EXIT
python3 -I "$EV/cdda-f1-later-round-1-spec/make_route426zt.py" "$EV/cdda-early-sdk-pd107-round-3/route426.c" "$W/zt.c"
python3 -I - "$W/zt.c" "$W/route.c" <<'PY'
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
cd "$TREE"
python3 -I - tests/test_games_native_cache.c "$W/fixture.c" "${SDP:-0}" <<'PY'
import sys
s = open(sys.argv[1]).read()
head = ("    bool *proof,uint32_t *layout_rule,bool heap_v201) {\n    io.allocator_seen=heap_v201;\n")
assert s.count(head) == 1
s = s.replace(head, head + "    if(!io.authored_resolution) {++io.builds;return kui_vmu_native_resolution_cache_build_heap(image,bytes,"
              "address,wire,wire_bytes,out,marks,rules,proof,layout_rule,heap_v201);}\n")
if len(sys.argv) > 3 and sys.argv[3] == '1':
    old = "    memcpy(before,module,sizeof(module));\n    memcpy(package.info.build"
    assert s.count(old) == 1
    s = s.replace(old, "    {static const uint8_t sdp[16]={'K','U','I','S','D','P','0','1',1,0,0,0,1,0,0,0};"
                  "memcpy(module+0x1f0u,sdp,sizeof(sdp));}\n" + old)
open(sys.argv[2], 'w').write(s)
PY
if [ "${DEBUG:-0}" = 1 ]; then python3 -I "$H/make_route_debug.py" "$W/fixture.c" "$W/test_games_native_cache.c"
else cp "$W/fixture.c" "$W/test_games_native_cache.c"; fi
SRC="src/core/vmu_native_program.c src/core/vmu_native_cache_seed.c src/core/vmu_native_resolution_cache.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c"
DEF="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_ZERO_TAIL_ALLOWED=1 ${EXTRA_DEF:-}"
cc -std=c11 -O1 -g -w -fno-pie -no-pie -Wl,--wrap=kui_sha256_update $DEF -I include -I "$W" -I tests \
  "$W/route.c" $SRC src/core/hash.c src/core/data.c -o "$W/route"
echo "tree $TREE; module $(sha256sum < "$MODULE" | cut -c1-64); switches: $DEF" >&2
python3 -I -c "
import sys;sys.path.insert(0,sys.argv[1]);import corpus
c=corpus.load();want=sys.argv[2:]
for i in sorted(c):
    if not want or c[i]['id'].split('-')[0] in want: print(c[i]['id']+'\t'+c[i]['path'])" "$EV/cdda-b2-study-2026-12-05" "$@" > "$W/paths.tsv"
if [ -n "${DUMP:-}" ]; then mkdir -p "$DUMP"; cp "$W/paths.tsv" "$DUMP/paths.tsv"; export DUMP_WIRE="$(readlink -f "$DUMP")/rec"; fi
cut -f2 "$W/paths.tsv" | ASAN_OPTIONS=detect_leaks=0 xargs -d '\n' "$W/route" "$MODULE" > "$W/rows.jsonl" 2> "$W/debug.txt"
python3 -I - "$W/paths.tsv" "$W/rows.jsonl" "$OUT" <<'PY'
import json, sys
ids = [l.split('\t')[0] for l in open(sys.argv[1])]
rows = [json.loads(l) for l in open(sys.argv[2])]
assert len(ids) == len(rows)
with open(sys.argv[3], 'w') as f:
    for i, r in zip(ids, rows):
        r['id'] = i; f.write(json.dumps(r, sort_keys=True) + '\n')
PY
if [ "${DEBUG:-0}" = 1 ]; then cp "$W/debug.txt" "$OUT.debug"; fi
echo "rows $(wc -l < "$OUT")" >&2
