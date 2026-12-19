#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Reruns this folder's host results. Nothing here is built for delivery.
# usage, from the repository root:
#   B2_CORPUS=BUNDLE bash docs/evidence/cdda-early-sdk-leftovers/rerun.sh BASE_TREE PROBE_TREE MAKELOG MODULE OUT
# BASE_TREE: a clean worktree at 0bc8f83d42a4. PROBE_TREE: the same with probe-scratch.patch applied.
# MAKELOG: the K-UI 0bc8f83d42a4 build's make log (its per-object switches; outputs/switches.txt is its -D part).
# MODULE: the standard CD music reader 78b9fec622e6 (KUI/MODULES file, SHA-256 3d55f24f...).
# OUT: a new folder for the results. The programs are read in place; no program bytes are printed or kept.
set -e
R=$(git rev-parse --show-toplevel); H=$R/docs/evidence/cdda-early-sdk-leftovers
BT=$(readlink -f "$1"); PT=$(readlink -f "$2"); ML=$(readlink -f "$3"); MOD=$(readlink -f "$4"); OUT=$(readlink -f "$5")
C=${B2_CORPUS:?}; mkdir -p "$OUT"; W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
F=$R/docs/evidence/cdda-cl-batch2-failure/real_route_prod.sh
IDS=$(python3 -I -c "import json;print(' '.join(json.loads(l)['id'].split('-')[0] for l in open('$H/outputs/base-426.jsonl')))")
# 1. The launch check over the 426, base and probe, with the standard reader's real payload.
REPO_TREE=$R KUI_MASK=0x37ff bash "$F" "$BT" "$ML" "$MOD" "$OUT/base-426.jsonl" $IDS
REPO_TREE=$R KUI_MASK=0x37ff bash "$F" "$PT" "$ML" "$MOD" "$OUT/probe-426.jsonl" $IDS
python3 -I "$H/summarize.py" "$R" "$OUT/base-426.jsonl" > "$OUT/group-f-base.txt"
python3 -I "$H/compare.py" "$OUT/base-426.jsonl" "$OUT/probe-426.jsonl" > "$OUT/probe-426-compare.txt"
# 2. The probes, on Shutokou Battle and three programs for comparison.
X="$BT/src/core/native_scan_index.c $BT/src/core/hash.c $BT/src/core/data.c"
# heap_probe: no switches (the plain scan); pd109_probe: pd 1.09 discovery's own K-UI switches.
cc -std=c11 -O1 -w -fno-pie -no-pie -I "$BT/include" -I "$BT/src/core" "$H/heap_probe.c" $X -o "$W/heap_probe"
PF=$(grep '^src/core/vmu_native_discovery_pd109.c:' "$H/outputs/switches.txt" | cut -d: -f2)
cc -std=c11 -O1 -w -fno-pie -no-pie $PF -I "$BT/include" -I "$BT/src/core" "$H/pd109_probe.c" $X -o "$W/pd109_probe"
bash "$H/build_gates.sh" "$BT" "$ML" "$W/g0"; bash "$H/build_gates.sh" "$PT" "$ML" "$W/g2"
for id in 1146-6107134-SHUTOKOU-BATTLE 243-T37001M-MY-TRACKMAN 573-T-9702N-HYDRO-THUNDER 1230-6107181-STAR-GLADIATOR-2; do
  P=$(python3 -I "$H/program_path.py" "$C" "$id")
  echo "== $id"; echo "-- heap_probe"; "$W/heap_probe" "$P"; echo "-- pd109_probe"; "$W/pd109_probe" "$P" | head -20
  echo "-- gates, baseline tree"; "$W/g0" "$P" 37ff; echo "-- gates, scratch patch"; "$W/g2" "$P" 37ff
done > "$OUT/probes.txt" 2>&1
python3 -I "$H/twin_start.py" "$(python3 -I "$H/program_path.py" "$C" 1146-6107134-SHUTOKOU-BATTLE)" > "$OUT/twin-start.txt"
echo "done: $OUT"
