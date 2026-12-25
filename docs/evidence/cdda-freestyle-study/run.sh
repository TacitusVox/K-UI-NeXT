#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Runs every host check of docs/cdda-freestyle-study.md except K-UI's own answer (README.md says how that one is run).
# usage: B2_CORPUS=<the folder that holds games/> bash run.sh TREE OUT_DIR
#   TREE: a checkout with include/ and src/ (the reader's disc code is compiled from it, unchanged).
#   LONG=1 also makes model-108-seconds.txt, the second reader's longer run (4 more minutes).
# The owner's program is read in place. The edited copy that the model starts is made in a temporary folder and deleted.
set -e
H=$(cd "$(dirname "$0")" && pwd); T=$(readlink -f "${1:?usage: run.sh TREE OUT_DIR}"); O=$(readlink -m "${2:?usage: run.sh TREE OUT_DIR}"); mkdir -p "$O"
G=${B2_CORPUS:?}/games; D=$G/464-T40214D-50-FREESTYLE-SCOOTER
X=$(mktemp -d); trap 'rm -rf "${X:?}"' EXIT
python3 -I "$H/facts.py" "$D" > "$O/facts.txt"
python3 -I "$H/area_search.py" "$D" > "$O/area-search.txt"
cc -std=c11 -O1 -Wall -Wextra -I "$T/include" "$H/apply_check.c" -o "$X/apply_check"
"$X/apply_check" "$D" "$X/edited.bin" > "$O/apply_check.txt"
cc -O2 -w -DKUI_RETAIL_GD_ASYNC=1 -DKUI_NATIVE_GD_SOUND_READ=1 -DKUI_RETAIL_NATIVE_DRIVE_STATE=1 -I "$T/include" -I "$T/src/loader" \
  "$H/model/fs_model.c" "$T/src/core/retail_gd.c" "$T/src/core/retail_image.c" -lm -o "$X/fs_model"
m() { "$X/fs_model" -d "$D" -l "$H/model/layout.txt" -lease 0x47000 "$@"; }
M="-m 8C0A4760:the-clear,2 -m 8C0AA400:the-callback-is-registered,2 -m 8C0AA350:the-byte,3 -m 8C0AA7C0:the-switch-off,2"
m -ms 1300 $M -ret 8C0B1270:heap-get > "$O/model-start.txt"           # today's list: every disc call, with its time
m -ms 5000 -nokeep | grep -A9 '^END' > "$O/model-no-edit.txt"         # the program as it is
m -ms 5000 | grep -A9 '^END' > "$O/model-todays-edit.txt"             # today's list: the clear skipped
m -ms 12000 -img "$X/edited.bin" -every 700:700:8 -rw 8C0A476C -rw 8C0AA350 > "$O/model-both-edits.txt"   # the proposed list, applied by
  # K-UI's code, with a button pressed now and then; it prints a line if the program reads one of the two changed places as data
WATCH2=1 m -ms 6000 -img "$X/edited.bin" | grep -A19 '^low area' > "$O/model-system-area.txt"   # the same, watching from 8C000000
m -ms 3000 -img "$X/edited.bin" -frees -btn 1500:2600:60E -m 8C0A7E20:leaves,1 | grep -E 'heap start|gives back|:leaves|@8C0A7E20|MENU VECTOR|^END' > "$O/model-leave.txt"   # A+B+X+Y+Start
  # at 1.5 s: what the game gives back of its memory, whether the reader accepts it, and where the way out ends
python3 -I "$H/tslib_scan.py" "$G" > "$O/same-library.txt"
if [ -n "${LONG:-}" ]; then   # past the game's own check at 100 seconds: it reads 8C056228, and would call one of the two marks
  m -ms 108000 -img "$X/edited.bin" -every 700:700:8 -rw 8C0A476C -rw 8C0AA350 -rw 8C056228 -m 8C0A7B80:quit-flag,3 -m 8C0A7E20:leave,3 > "$X/long.txt"
  { grep -A9 '^END' "$X/long.txt"; grep -o 'READ of watched [0-9A-F]*' "$X/long.txt" | sort | uniq -c; } > "$O/model-108-seconds.txt"
fi
cat "$O/apply_check.txt"; for f in no-edit todays-edit both-edits; do echo "== $f"; grep -h -A4 '^low area' "$O/model-$f.txt" | grep -v GETSCD; done; grep -v 'base AC00F7' "$O/same-library.txt"
