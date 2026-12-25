#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# prototype.patch on a copy of the files it changes: the repository's own table tests on the owner's programs, and what the
# reader's start-up then does to each program. Nothing in the repository changes, and no reader is built.
# usage: B2_CORPUS=DIR prototype.sh [COMMIT] > prototype.txt      COMMIT: the reader line, 691b5806 or later (default 691b5806)
set -e
H=$(cd "$(dirname "$0")" && pwd); G=$B2_CORPUS/games; TOP=$(git -C "$H" rev-parse --show-toplevel); C=$(git -C "$TOP" rev-parse --short=8 "${1:-691b5806}")
T=$(mktemp -d); trap 'rm -rf "${T:?}"' EXIT
git -C "$TOP" archive "$C" include src/core tests/test_game_memory_fit.c tests/test_game_memory_fit.py tests/test_stage_memory_fit.py \
  tests/test_game_tv60.c tests/test_game_tv60.py tests/test_stage_tv60.py Makefile Makefile.vmu-native-toy-suite | tar -x -C "$T"
patch -s -p1 -d "$T" < "$H/prototype.patch"
US=$G/1220-T17702N-SPEED-DEVILS EU=$G/1218-T17702D-50-SPEED-DEVILS JP=$G/1219-T17702M-SPEED-DEVILS
SIX="$US/1ST_READ.BIN $US/IP.BIN $EU/1ST_READ.BIN $EU/IP.BIN $JP/1ST_READ.BIN $JP/IP.BIN"
TV="$G/495-T7008D-50-GIGA-WING/1ST_READ.BIN $G/495-T7008D-50-GIGA-WING/IP.BIN"
M=$G/951-T-45006D50-MONACO-GRAND-PRIX-RACING-SIMULATION-2-ON-LINE; TV="$TV $M/1ST_READ.BIN $M/IP.BIN"
cd "$T"; export PYTHONDONTWRITEBYTECODE=1
echo "prototype.patch at $C"
echo "== the memory table, switch off (the rows of 5b)"; python3 tests/test_game_memory_fit.py $SIX
echo "== the memory table, switch on";                   python3 tests/test_game_memory_fit.py --speed-devils $SIX
echo "== the 60 Hz table, switch off";                   python3 tests/test_game_tv60.py $TV
echo "== the 60 Hz table, switch on";                    python3 tests/test_game_tv60.py --speed-devils $TV $EU/1ST_READ.BIN $EU/IP.BIN
echo "== the reader's order at the hand-over, switch on"
${CC:-cc} -std=c11 -O1 -Wall -Wextra -Werror -DKUI_NATIVE_SPEED_DEVILS_FIT=1 -I include "$H/apply_rows.c" src/core/hash.c src/core/data.c \
  src/core/vmu_native_program.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c -o apply_rows
for d in "$US" "$EU" "$JP"; do ./apply_rows "$d/1ST_READ.BIN" "$d/IP.BIN" 1; done
./apply_rows "$EU/1ST_READ.BIN" "$EU/IP.BIN" 0
