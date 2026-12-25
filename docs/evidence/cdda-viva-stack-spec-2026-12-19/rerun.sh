#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Reruns the Viva stack spec's host probes. Host only; builds nothing for
# delivery and runs nothing on a console.
#
# Usage: rerun.sh VIVA_DIR GAMES_DIR BUILD_DIR SCRATCH
#   VIVA_DIR   the folder holding Viva's IP.BIN and 1ST_READ.BIN (read in place)
#   GAMES_DIR  the corpus folder (one subfolder per games.json entry)
#   BUILD_DIR  a reader build folder (V's build/r-V, or later V-prime's)
#   SCRATCH    an empty scratch folder for the probe binary and outputs
set -eu
[ $# -eq 4 ] || { echo "usage: $0 VIVA_DIR GAMES_DIR BUILD_DIR SCRATCH" >&2; exit 2; }
VIVA=$1 GAMES=$2 BUILD=$3 OUT=$4
E=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$E/../../.." && pwd)
STUDY=$REPO/docs/evidence/cdda-viva-stack-study-2026-12-19
# -I ignores PYTHON* variables, so -B keeps sh4.py from leaving a __pycache__.
mkdir -p "$OUT"

cc -std=c11 -Wall -Wextra -I"$REPO/include" "$E/windows.c" -o "$OUT/windows"
"$OUT/windows" > "$OUT/windows.txt"
python3 -I -B "$E/boot2.py" "$STUDY" "$VIVA/IP.BIN" "$VIVA/1ST_READ.BIN" "$OUT/boot2.txt"
python3 -I -B "$E/top_symbols.py" "$BUILD" "$OUT/top-symbols.txt"
python3 -I -B "$E/others.py" "$GAMES" "$REPO/docs/evidence/cd-audio-corpus-2026-11-20/games.json" "$OUT/others.txt"

for f in windows boot2 others; do
    if cmp -s "$OUT/$f.txt" "$E/$f.txt"; then echo "$f.txt: same"; else echo "$f.txt: DIFFERS"; fi
done
if cmp -s "$OUT/top-symbols.txt" "$E/top-symbols-V.txt"; then
    echo "top-symbols.txt: same as V's"
else
    echo "top-symbols.txt: differs from V's (expected for another build; read it)"
fi
