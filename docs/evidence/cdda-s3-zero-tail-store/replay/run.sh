#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
set -euo pipefail
unset DUMP PRELOAD VMU
module="$(realpath "$1")/docs/evidence/cdda-s5-cached-route-bind/retail-native-cdda-713ffc33dbcf.kui"
mkdir -p results
split -n r/2 -d paths.tsv part-
for tree in base s3; do mkdir -p "$tree/card"; done
for p in 00 01; do
  for tree in base s3; do
    (
      export DUMP="$PWD/$tree/card"
      "$tree"/route "$module" <"part-$p" >"$tree/two.$p"
      unset DUMP
      if [[ "$tree" = s3 ]]; then
        export PRELOAD="$PWD/s3/card"
        base/route "$module" <"part-$p" >"base/reload.$p"
        s3/route "$module" <"part-$p" >"s3/reload.$p"
      fi
    ) &
    pids+=($!)
  done
done
for p in "${pids[@]}"; do wait "$p"; done
for tree in base s3; do
  for mode in two reload; do
    LC_ALL=C sort "$tree/$mode".0? >"results/$tree-$mode.jsonl"
    [[ $(wc -l <"results/$tree-$mode.jsonl") = 426 ]]
  done
done
