#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1's later kinds, round 3 spec: the stage's growth over the 426. Every record the prototype K-UI in K_TREE writes
# (round 1's dump_records.sh with EXTRA_DEF added to its switches, for MODULE's word) through round 1's
# stage_check.c, built once in R_TREE with ZT=1, against a stage that ends at END_A (round 1's delivered stage) and
# at END_B (the prototype's): the extent, the zero-tail selection, the replay, the release head, the SDK coherence
# and the bottom placement. No stack pointer is given. Writes OUT.jsonl (one line per record with both answers)
# and prints the rows whose answers differ.
# usage: B2_CORPUS=... EXTRA_DEF=... stage426_end.sh K_TREE R_TREE MODULE.kui END_A END_B OUT
set -e
E=$(cd "$(dirname "$0")" && pwd); R1=$E/../cdda-f1-later-round-1-spec
KT=$(readlink -f "$1"); RT=$(readlink -f "$2"); MODULE=$(readlink -f "$3"); A=$4; B=$5; OUT=$6
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
python3 -I - "$R1/dump_records.sh" "$W/dump_records.sh" "$R1" <<'PY'
import sys
s = open(sys.argv[1]).read()
old = 'E=$(cd "$(dirname "$0")" && pwd)\n'
assert s.count(old) == 1
s = s.replace(old, 'E=%s\n' % sys.argv[3])
old = '-DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_ZERO_TAIL_ALLOWED=1"\n'
assert s.count(old) == 1
s = s.replace(old, '-DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_ZERO_TAIL_ALLOWED=1 ${EXTRA_DEF:-}"\n')
open(sys.argv[2], 'w').write(s)
PY
bash "$W/dump_records.sh" "$KT" "$MODULE" "$W/r"
test "$(wc -l < "$W/r/paths.tsv")" = 426
ZT=1 bash "$R1/build_stage_check.sh" "$RT" "$W/stage_check"
n=0; : > "$OUT.jsonl"
while IFS="$(printf '\t')" read -r id path; do
    n=$((n+1))
    [ -f "$W/r/rec.$n" ] || continue
    a=$("$W/stage_check" "$path" "$W/r/rec.$n" 0 "$A" || true); b=$("$W/stage_check" "$path" "$W/r/rec.$n" 0 "$B" || true)
    printf '{"id":"%s","end_a":%s,"end_b":%s}\n' "$id" "$a" "$b" >> "$OUT.jsonl"
done < "$W/r/paths.tsv"
python3 -I - "$OUT.jsonl" "$A" "$B" <<'PY'
import json, sys
rows = [json.loads(l) for l in open(sys.argv[1])]
diff = [r for r in rows if r['end_a'] != r['end_b']]
print('records', len(rows), 'stage ends', sys.argv[2], sys.argv[3], 'answers the same', len(rows) - len(diff), 'differ', len(diff))
for k in ('replay', 'release_head', 'coherence', 'placed'):
    print('%s true: at %s %d, at %s %d' % (k, sys.argv[2], sum(bool(r['end_a'].get(k)) for r in rows),
                                         sys.argv[3], sum(bool(r['end_b'].get(k)) for r in rows)))
# The lowest begin of a pool among the records, against the two ends (the lease takes the pool's first bytes).
pools = sorted((int(r['end_b']['pool'][0], 16), r['id']) for r in rows if r['end_b'].get('pool'))
above = [p for p in pools if p[0] >= 0x8ce00000]
print('pools that begin at or above 8CE00000:', len(above), ' '.join('%s %08X' % (i, p) for p, i in above))
for r in diff:
    print(' ', r['id'], '\n    end_a', json.dumps(r['end_a'], sort_keys=True), '\n    end_b', json.dumps(r['end_b'], sort_keys=True))
PY
