#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1b step 0 (the spec's stage_f2.sh, with R_BASE_EXTRA for the base stage): what the reader's stage does with K-UI's records, as round 1's
# stage426.sh (docs/evidence/cdda-f1-later-round-1-spec/), with the second family-3 form. K-UI's records of all 426
# programs are written by route_run.sh (DUMP) in K_TREE with K_DEF and MODULE's word; each goes through round 1's
# stage_check.c built twice with the CD music reader's stage switches (round 1's build_stage_check.sh, ZT=1):
# in BASE_R as it is (round 1's stage), and in PROTO_R with R_EXTRA (the prototype's KUI_NATIVE_EARLY_P2_FORM2).
# NAMED=id:sp,... also runs the named records with the start-up model's stack pointer at the heap call.
# Writes OUT.jsonl (both answers per record) and prints the rows whose answers differ.
# usage: B2_CORPUS=... K_DEF=... R_EXTRA=... [NAMED=...] stage_f2.sh K_TREE BASE_R PROTO_R MODULE.kui STAGE_END OUT
set -e
H=$(cd "$(dirname "$0")" && pwd); E=$(git -C "$H" rev-parse --show-toplevel)/docs/evidence/cdda-f1-later-round-1-spec
KT=$(readlink -f "$1"); BR=$(readlink -f "$2"); PR=$(readlink -f "$3"); MODULE=$(readlink -f "$4"); END=$5; OUT=$6
WP=$(mktemp -d); WN=w; W="$WP/$WN"; mkdir "$W"; trap 'rm -rf "${WP:?}/${WN:?}"; rmdir "${WP:?}"' EXIT
EXTRA_DEF="$K_DEF" DUMP="$W/r" bash "$H/../cdda-f1-later-round-1b-spec/route_run.sh" "$KT" "$MODULE" "$W/rows.jsonl" 2>"$W/k.err"
test "$(wc -l < "$W/r/paths.tsv")" = 426
RDEF="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_RAM_END=1 -DKUI_NATIVE_HEAP_RESTART=1 -DKUI_NATIVE_DRIVER_RESTART=1 -DKUI_NATIVE_ZERO_TAIL=1"
SRC="src/core/vmu_native_program.c src/core/vmu_native_cache_seed.c src/core/vmu_native_resolution_cache.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c src/core/vmu_native_stage_placement.c"
build() { # TREE EXTRA OUT
  local d; d=$(mktemp -d "$1/tests/.stage-check-XXXXXX"); cp "$E/stage_check.c" "$d/stage_check.c"
  ( cd "$1" && cc -std=c11 -O1 -g -w -fno-pie -no-pie $RDEF $2 -I include -I . "$d/stage_check.c" $SRC src/core/hash.c src/core/data.c -o "$3" )
  rm -rf "${d:?}"; echo "stage tree ${1##*/} [$RDEF $2]" >&2
}
build "$BR" "${R_BASE_EXTRA:-}" "$W/stage_base"; build "$PR" "${R_EXTRA:-}" "$W/stage_proto"
head -1 "$W/k.err" >&2
n=0; : > "$OUT.jsonl"
while IFS="$(printf '\t')" read -r id path; do
    n=$((n+1)); [ -f "$W/r/rec.$n" ] || continue
    b=$("$W/stage_base" "$path" "$W/r/rec.$n" 0 "$END" || true); p=$("$W/stage_proto" "$path" "$W/r/rec.$n" 0 "$END" || true)
    printf '{"id":"%s","record":"%s","base":%s,"proto":%s}\n' "$id" "$(head -c 1024 "$W/r/rec.$n" | sha256sum | cut -c1-64)" "$b" "$p" >> "$OUT.jsonl"
    for a in ${NAMED//,/ }; do
        if [ "${a%%:*}" = "${id%%-*}" ]; then
            echo "$id base  $("$W/stage_base" "$path" "$W/r/rec.$n" "${a##*:}" "$END" || true)"
            echo "$id proto $("$W/stage_proto" "$path" "$W/r/rec.$n" "${a##*:}" "$END" || true)"
        fi
    done
done < "$W/r/paths.tsv"
python3 -I - "$OUT.jsonl" <<'PY'
import json, sys
rows = [json.loads(l) for l in open(sys.argv[1])]
diff = [r for r in rows if r['base'] != r['proto']]
print('records', len(rows), 'stage answers the same', len(rows) - len(diff), 'differ', len(diff))
print('base stage replays', sum(r['base']['replay'] for r in rows), 'prototype stage replays', sum(r['proto']['replay'] for r in rows))
for k in ('release_head', 'coherence', 'placed'):
    print('prototype stage %s true' % k, sum(bool(r['proto'].get(k)) for r in rows))
for r in diff:
    print(' ', r['id'], '\n    base ', json.dumps(r['base'], sort_keys=True), '\n    proto', json.dumps(r['proto'], sort_keys=True))
PY
