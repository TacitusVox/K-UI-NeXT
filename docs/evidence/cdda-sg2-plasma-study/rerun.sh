#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Reruns this folder's host results. Nothing here is built, and nothing was
# run on a console.
# usage, from the repository root:
#   B2_CORPUS=BUNDLE bash docs/evidence/cdda-sg2-plasma-study/rerun.sh OUT
# BUNDLE: the owner's corpus bundle (library.json; games/<id>/1ST_READ.BIN,
# IP.BIN and MANATEE.DRV), read in place. OUT: a new folder for the results.
# Every script runs under python3 -I -B (no bytecode written) and prints
# addresses, sizes, counts and a few values only.
set -e
R=$(git rev-parse --show-toplevel); H=$R/docs/evidence/cdda-sg2-plasma-study
C=${B2_CORPUS:?}; mkdir -p "$1"; OUT=$(readlink -f "$1")
IDS="1230-6107181-STAR-GLADIATOR-2 1231-T1204M-STAR-GLADIATOR-2 890-T7005D-50-PLASMA-SWORD 891-T1207N-PLASMA-SWORD"
: > "$OUT/rows.txt"; : > "$OUT/heap-users.txt"; : > "$OUT/above-end.txt"; : > "$OUT/facts.txt"; : > "$OUT/sound.txt"; : > "$OUT/layout.txt"
for id in $IDS; do
  P=$C/games/$id/1ST_READ.BIN; I=$C/games/$id/IP.BIN
  { echo "######## $id"; python3 -I -B "$H/layout.py" "$P"; } >> "$OUT/layout.txt"
  { echo "######## $id"; python3 -I -B "$H/rows4.py" "$P" "$I"; } >> "$OUT/rows.txt"
  { echo "######## $id"; python3 -I -B "$H/heapusers.py" "$P"; } >> "$OUT/heap-users.txt"
  { echo "######## $id"; python3 -I -B "$H/above.py" "$P"; } >> "$OUT/above-end.txt"
  # Plasma Sword E also: its 50/60 Hz screen, first start-up call, main and heap finish.
  X=""; case $id in 890-*) X="8c8b3f60 8c8b3fca 8c807280 8c8c6f3a";; esac
  { echo "######## $id"; python3 -I -B "$H/facts.py" "$P" $X; } >> "$OUT/facts.txt"
  { echo "######## $id"; python3 -I -B "$H/sound.py" "$P" "$C/games/$id/MANATEE.DRV"; } >> "$OUT/sound.txt"
done
# The start-up calls: Star Gladiator 2 (J, 6107181) once; Plasma Sword (E) twice.
{ echo "######## 1230-6107181-STAR-GLADIATOR-2 (main set-up, start-up)"
  python3 -I -B "$H/calls.py" "$C/games/1230-6107181-STAR-GLADIATOR-2/1ST_READ.BIN" 8 8c806760 8c862d00
  echo "######## 890-T7005D-50-PLASMA-SWORD (main, 50/60 Hz screen, shut-down, main set-up, start-up)"
  python3 -I -B "$H/calls.py" "$C/games/890-T7005D-50-PLASMA-SWORD/1ST_READ.BIN" 8 \
      8c807280 8c8b3f60 8c863728 8c8a0d20 8c806bb4 8c806e20 8c8635e0
} > "$OUT/start-calls.txt"
# Plasma Sword (E): the shut-down between its starts reaches the SDK's Maple
# finish; set against the reader's controller-shutdown body.
python3 -I -B "$H/finish.py" "$C/games/890-T7005D-50-PLASMA-SWORD/1ST_READ.BIN" 8c863728 8c8635e0 \
    > "$OUT/controller-finish.txt"
# The SDK libraries' version text: the four, and Wetrix+ (US), the pd 1.09
# program accepted with CD music on 12 December, for comparison.
for id in $IDS 1444-T8111N-WETRIXPLUS; do
  echo "######## $id"; python3 -I -B "$H/libs.py" "$C/games/$id/1ST_READ.BIN"
done > "$OUT/libraries.txt"
# The memory-fit edits (rows.txt) against the VGA catalog's spans for the
# same programs, from this tree's catalog source.
python3 -I -B "$H/vga_overlap.py" "$R/include/kui/game_vga_catalog.inc" "$OUT/rows.txt" > "$OUT/vga-overlap.txt"
# Star Gladiator 2 trial: the function around the first computed-size heap
# request (8c8cfc8a), the calls it makes in order.
{ echo "######## 1230-6107181-STAR-GLADIATOR-2 (the first computed-size request's function)"
  python3 -I -B "$H/calls.py" "$C/games/1230-6107181-STAR-GLADIATOR-2/1ST_READ.BIN" 8 8c8cfc64
} > "$OUT/file-load-calls.txt"
