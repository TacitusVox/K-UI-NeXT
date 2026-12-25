#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Deep Fighter fix A spec, 20 December 2026: reproduce every file in outputs/.
# Host only. The owner's programs are read in place with python3 -I and never
# copied; outputs hold addresses, hashes and counts.
#
# usage: sh rerun.sh <games folder> <scratch dir> [standalone build folder]
#   <games folder>: the corpus folders, checked against the corpus record's hashes
#   <scratch dir>:  where Flycast's file is fetched and the models are built
#   [standalone build folder]: a Makefile.native-standalone-general build holding
#                   resident-sci.elf and resident-sci.bin (default
#                   build/native-standalone-general, the 7 December build at
#                   f8988c28); room.txt is skipped when it is absent
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/../../.." && pwd)
DIAG="$REPO/docs/evidence/cdda-deep-fighter-ret-2026-12-20"
G=$1
T=$2
B=${3:-$REPO/build/native-standalone-general}
O="$HERE/outputs"
mkdir -p "$T" "$O"

# 1. Flycast's BIOS model at the commit the Windows CE record pins.
curl -sS -m 60 -o "$T/reios.cpp" \
  https://raw.githubusercontent.com/flyinghead/flycast/04669ebe4164bb589e6a2050aa1559724aa94291/core/reios/reios.cpp
python3 -I "$HERE/flycast_case2.py" "$T/reios.cpp" >"$O/flycast-case2.txt"

# 2. The diagnosis's model with fix A's answer, and two mutations.
python3 -I "$DIAG/patch_emu.py" "$REPO/docs/evidence/cdda-f1-study-2026-12-11/emu.c" "$T/emu-df.c"
python3 -I "$HERE/model_fix_a.py" patch "$T/emu-df.c" "$T/emu-fixa.c"
gcc -O2 -DEMU_HITS=40 -o "$T/emu-fixa" "$T/emu-fixa.c" 2>"$T/gcc.log"
python3 -I "$HERE/model_fix_a.py" run "$T/emu-fixa" "$G" "$DIAG/outputs/sites.json" "$DIAG" "$O/model-fix-a.txt"

# 3. The corpus: function 2 callers and the three windows.
python3 -I "$HERE/corpus_fn2_window.py" "$G" "$REPO/docs/evidence/cd-audio-corpus-2026-11-20/games.json" \
    "$DIAG" "$O/corpus-fn2-window.txt"
python3 -I "$HERE/corpus_fn2_named.py" "$G" "$REPO/docs/evidence/cd-audio-corpus-2026-11-20/games.json" \
    "$REPO/docs/evidence/cdda-f1-later-round-3/console-2026-12-14/diagnosis/fn2_reach.py" "$O/corpus-fn2-named.txt"

# 4. The room in the installed standalone's low resident.
if [ -f "$B/resident-sci.elf" ]; then
  python3 -I "$HERE/room.py" "$REPO/.deps/sh-elf/bin/sh-elf-readelf" "$B/resident-sci.elf" "$B/resident-sci.bin" \
      "$REPO/resources/distribution/apps/games/retail-native-standalone.kui" >"$O/room.txt"
else
  echo "room.txt skipped: no $B/resident-sci.elf" >&2
fi

(cd "$O" && sha256sum corpus-fn2-named.txt corpus-fn2-window.txt flycast-case2.txt model-fix-a.txt room.txt)
