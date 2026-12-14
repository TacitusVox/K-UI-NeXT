#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# stage_replay.sh: the pd 1.07 round 4 spec's 3.9 (which side changes). K-UI's records for the named
# programs, written by the launch check (round 3's route426.c) compiled in K_TREE (the prototype), are
# replayed by kui_vmu_native_resolution_cache_replay() compiled from R_TREE (the accepted source, which the
# CD music reader is built from) with the reader stage's own switches: the replay the stage runs before the
# game starts (src/loader/vmu_native_passive_stage.inc). No K-UI rule or discovery switch is set there.
# usage, from the repository root:
#   B2_CORPUS=... bash docs/evidence/cdda-early-sdk-pd107-round-4-spec/stage_replay.sh K_TREE R_TREE MODULE.kui ID...
# Prints, per program: the proved extent, the replay's answer and the record's families and call fields.
# The records are written to a temporary folder and removed; no program bytes are printed.
set -e
R=$(git rev-parse --show-toplevel)
KT=$(readlink -f "$1"); RT=$(readlink -f "$2"); MODULE=$(readlink -f "$3"); shift 3
E=$R/docs/evidence/cdda-early-sdk-pd107-round-3
H=$R/docs/evidence/cdda-early-sdk-pd107-round-4-spec
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
SRC="src/core/vmu_native_program.c src/core/vmu_native_cache_seed.c src/core/vmu_native_resolution_cache.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c"
# K-UI's side: route426.c, writing each READY record (1024 bytes and its 32-byte pin) to $DUMP_WIRE.N.
python3 -I - "$E/route426.c" "$W/route426_dump.c" <<'PY'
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
KDEF="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1"
cc -std=c11 -O1 -g -w -fno-pie -no-pie -Wl,--wrap=kui_sha256_update $KDEF -I include -I "$W" -I tests \
  "$W/route426_dump.c" $SRC src/core/hash.c src/core/data.c -o "$W/route426_dump"
# The reader's side: the stage's switches for these files (Makefile.vmu-native-toy-suite with round 3's
# recipe: TOY_EXIT_RULE_FORMS, TOY_HEAP_V201, TOY_EARLY_SDK, TOY_PD107, TOY_PD107_RAM_END and the restarts).
cd "$RT"
RDEF="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_RAM_END=1 -DKUI_NATIVE_HEAP_RESTART=1 -DKUI_NATIVE_DRIVER_RESTART=1"
cc -std=c11 -O1 -g -w -fno-pie -no-pie $RDEF -I include "$H/stage_replay.c" $SRC src/core/hash.c src/core/data.c \
  -o "$W/stage_replay"
python3 -I -c "
import sys;sys.path.insert(0,sys.argv[1]);import corpus
c=corpus.load();want=sys.argv[2:]
print('\n'.join(c[i]['id']+'\t'+c[i]['path'] for i in sorted(c) if any(c[i]['id'].split('-')[0]==w for w in want)))" \
  "$R/docs/evidence/cdda-b2-study-2026-12-05" "$@" > "$W/paths.tsv"
cut -f2 "$W/paths.tsv" | DUMP_WIRE="$W/rec" xargs -d '\n' "$W/route426_dump" "$MODULE" > "$W/rows.jsonl"
n=0
while IFS="$(printf '\t')" read -r id path; do
    n=$((n+1))
    printf '%s: K-UI %s; ' "$id" "$(sed -n ${n}p "$W/rows.jsonl" | python3 -I -c 'import json,sys;print(json.load(sys.stdin)["result"])')"
    if [ -f "$W/rec.$n" ]; then "$W/stage_replay" "$path" "$W/rec.$n" || true; else echo "no record"; fi
done < "$W/paths.tsv"
