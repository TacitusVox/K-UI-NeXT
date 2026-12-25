#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# pd 1.07 nesting check (docs/cdda-early-sdk-pd107-spec.md, section 1, condition 1): a static read of the ten.
# usage: sh docs/evidence/cdda-early-sdk-pd107-nesting-2026-12-12/rerun.sh BUNDLE OUT
#   BUNDLE: the unpacked CD-audio bundle of 20 November (the folder with games/).
#   OUT: an empty scratch folder outside the repository.
# Run from the repository root. The programs are read in place by python3 -I only; nothing of theirs is written
# except ids, addresses, literal values, opcodes of single words, counts and hashes. Inputs from the pd 1.07
# study's stored outputs (sci107.json for the stub and the unrolled initializer, heap101.json for the heap calls).
set -eu
BUNDLE=$1
OUT=$2
E=docs/evidence/cdda-early-sdk-pd107-nesting-2026-12-12
S=docs/evidence/cdda-early-sdk-pd107-2026-12-12/outputs
mkdir -p "$OUT"
python3 -I $E/nest107.py "$BUNDLE/games" $S/sci107.json $S/heap101.json "$OUT/nest107.json" > "$OUT/nest107.txt"
for f in nest107.json nest107.txt; do
  if cmp -s "$OUT/$f" "$E/outputs/$f"; then echo "$f: equal to the stored output"; else echo "$f: DIFFERS"; fi
done
cd "$OUT" && sha256sum nest107.json nest107.txt
