#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# batch.sh FRAMES "NAME PROGRAM [KSIM_...=...] [-- extras]" ...   four runs at a time (LIMIT seconds each), then a line for each
H=$(dirname "$(realpath "$0")") frames=$1; shift; dirs=()
for job in "$@"; do
  read -r name program rest <<<"$job"; dirs+=("${RUNS:?}/$name")
  while [ "$(jobs -rp | wc -l)" -ge 4 ]; do wait -n; done
  timeout "${LIMIT:-170}" "$H/run.sh" "$name" "$program" "$frames" $rest &
done
wait; python3 -B "$H/table.py" "${dirs[@]}"
