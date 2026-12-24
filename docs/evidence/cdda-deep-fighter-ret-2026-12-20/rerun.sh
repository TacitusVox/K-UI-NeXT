#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Deep Fighter RET study, 20 December 2026: reproduce every file in
# outputs/. Host only. The owner's programs are read in place with
# python3 -I and never copied; outputs hold addresses, hashes and counts.
#
# usage: sh rerun.sh <games folder> <scratch dir>
#   <games folder>: the corpus folders (226-T17704D-05-DEEP-FIGHTER/...),
#                   checked against the hashes in README.md
#   <scratch dir>:  where the model is built and the reader worktree goes
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/../../.." && pwd)
G=$1
T=$2
O="$HERE/outputs"
mkdir -p "$T" "$O"

# 1. The SH-4 model: the F-1 study's emu.c with this study's opt-in options.
python3 -I "$HERE/patch_emu.py" "$REPO/docs/evidence/cdda-f1-study-2026-12-11/emu.c" "$T/emu-df.c"
gcc -O2 -DEMU_HITS=40 -o "$T/emu-df" "$T/emu-df.c" 2>"$T/gcc.log"

# 2. The routines on the path to the exit, in each of the four programs,
#    and the header parse modelled on K-UI's memory and on the BIOS's.
python3 -I "$HERE/find_sites.py" "$G" "$O/sites.json" >"$O/sites.txt"

# 3. The model runs: the check alone, and the start (check-runs.txt,
#    start-runs.txt, start-226-nothing-skipped.txt).
python3 -I "$HERE/run_emu.py" "$T/emu-df" "$G" "$O/sites.json" "$O" >/dev/null

# 4. The corpus: which programs read the current disc's header.
python3 -I "$HERE/corpus_header_readers.py" "$G" \
    "$REPO/docs/evidence/cd-audio-corpus-2026-11-20/games.json" "$O/corpus-header-readers.txt" >/dev/null

# 5. The readers: production source and modules against the map build.
(cd "$REPO" && python3 -I "$HERE/hook_in_modules.py" "$REPO" 5032d31d211d 51494846b661 \
    docs/evidence/cdda-speed-devils-ram-map/retail-native-standalone-51494846b661.kui \
    resources/distribution/apps/games/retail-native-standalone.kui) >"$O/reader-modules.txt"

# 6. The map build rebuilt from its commit; which code shows RET.
sh "$HERE/reader_check.sh" "$T" "$O/reader-ret-sites.txt" >/dev/null

(cd "$O" && sha256sum check-runs.txt corpus-header-readers.txt reader-modules.txt \
    reader-ret-sites.txt sites.json sites.txt start-226-nothing-skipped.txt start-runs.txt)
