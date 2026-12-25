#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
set -euo pipefail
tree=$(realpath "$1")
out=$(realpath "$2")
ev=$tree/docs/evidence
old=$ev/cdda-disc-check-a1
route=$ev/cdda-f1-later-round-1b-spec
: "${B2_CORPUS:?unpacked startup bundle required}"
opts="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1 -DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1 -DKUI_NATIVE_ZERO_TAIL_MARKS=1 -DKUI_NATIVE_ZERO_TAIL_STORE=1"
SDP=1 EXTRA_DEF="$opts" bash "$route/route_run.sh" "$tree" "$old/retail-native-cdda-75805fbde542.kui" "$out/s3-route.jsonl"
python3 -I "$route/cmp_rows.py" "$old/outputs/check4-route-E-a1.jsonl" "$out/s3-route.jsonl"
cmp "$old/outputs/check4-route-E-a1.jsonl" "$out/s3-route.jsonl"
sha256sum < "$out/s3-route.jsonl"
