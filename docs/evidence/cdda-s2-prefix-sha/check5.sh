#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Fix S2, check 5 (docs/cdda-s2-prefix-sha-spec.md 7): every field of two launches. The S3 spec's s23_run.sh on the
# 426 with the merged base tree (50a47102) and with the commit's tree (-DKUI_NATIVE_ZERO_TAIL_MARKS=1), then the S2
# spec's compare_s2.py.
# usage: B2_CORPUS=... check5.sh BASE_TREE S2_TREE OUTDIR
set -e
H=$(cd "$(dirname "$0")" && pwd); EV=$(git -C "$H" rev-parse --show-toplevel)/docs/evidence
B=$(readlink -f "$1"); N=$(readlink -f "$2"); O=$(readlink -f "$3")
bash $EV/cdda-s3-zero-tail-store-spec/s23_run.sh "$B" "$O/check5-two-base.jsonl" 2> "$O/check5-run.log"
EXTRA_DEF=-DKUI_NATIVE_ZERO_TAIL_MARKS=1 bash $EV/cdda-s3-zero-tail-store-spec/s23_run.sh "$N" "$O/check5-two-s2.jsonl" 2>> "$O/check5-run.log"
sed -i "s#$B#<base tree>#g; s#$N#<S2 tree>#g" "$O/check5-run.log"
python3 -I $EV/cdda-s2-prefix-sha-spec/compare_s2.py "$O/check5-two-base.jsonl" "$O/check5-two-s2.jsonl" > "$O/check5-compare.txt"
{ echo "base rows equal to the spec's two-base.jsonl: $(cmp -s "$O/check5-two-base.jsonl" $EV/cdda-s2-prefix-sha-spec/outputs/two-base.jsonl && echo yes || echo no)"
  echo "S2 rows equal to the spec's two-s2.jsonl: $(cmp -s "$O/check5-two-s2.jsonl" $EV/cdda-s2-prefix-sha-spec/outputs/two-s2.jsonl && echo yes || echo no)"; } >> "$O/check5-compare.txt"
cat "$O/check5-compare.txt"
