#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds, round 1 spec, check 6 prototype over the 426: every record the prototype K-UI writes (K_TREE,
# MODULE's word) through stage_check.c built twice with the CD music reader's stage switches: in BASE_R (the
# accepted source) and in PROTO_R with KUI_NATIVE_ZERO_TAIL. No stack pointer is given (the stack fields are left
# out). Writes OUT.jsonl (one line per record with both answers) and prints the rows whose answers differ.
# usage: B2_CORPUS=... stage426.sh K_TREE BASE_R PROTO_R MODULE.kui OUT
set -e
E=$(cd "$(dirname "$0")" && pwd)
KT=$(readlink -f "$1"); BR=$(readlink -f "$2"); PR=$(readlink -f "$3"); MODULE=$(readlink -f "$4"); OUT=$5
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
bash "$E/dump_records.sh" "$KT" "$MODULE" "$W/r"
test "$(wc -l < "$W/r/paths.tsv")" = 426
ZT=0 bash "$E/build_stage_check.sh" "$BR" "$W/stage_base"
ZT=1 bash "$E/build_stage_check.sh" "$PR" "$W/stage_proto"
n=0; : > "$OUT.jsonl"
while IFS="$(printf '\t')" read -r id path; do
    n=$((n+1))
    [ -f "$W/r/rec.$n" ] || continue
    b=$("$W/stage_base" "$path" "$W/r/rec.$n" 0 8CED6388 || true); p=$("$W/stage_proto" "$path" "$W/r/rec.$n" 0 8CED6388 || true)
    printf '{"id":"%s","base":%s,"proto":%s}\n' "$id" "$b" "$p" >> "$OUT.jsonl"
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
