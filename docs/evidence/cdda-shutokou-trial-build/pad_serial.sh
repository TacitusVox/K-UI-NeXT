#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Host check 4 (docs/cdda-shutokou-trial-study.md 7.7): the study's twin_pad.py and twin_serial.py on this commit's
# source, in a scratch copy with the study's pad-harness.diff on the test harness alone. The owner's program is read in place.
# usage, from the tree: B2_CORPUS=<bundle> [STUDY=<the study's evidence folder>] pad_serial.sh SCRATCH OUT.txt
set -e; [ ! -e "$1/tree" ] || { echo "SCRATCH is not empty"; exit 2; }
H=$(cd "$(dirname "$0")" && pwd); STUDY=${STUDY:-$H/../cdda-shutokou-trial-study}; STUDY=$(readlink -f "$STUDY")
mkdir -p "$1/tree" "$1/lib"; T=$(readlink -f "$1"); O=$(readlink -f "$2"); R=$(pwd)
git archive HEAD include src tests tools | tar -x -C "$T/tree"
patch -s -p1 --no-backup-if-mismatch -d "$T/tree" < "$STUDY/pad-harness.diff"
export PROOF=$T/tree OUT=$T/lib TREE=$R TRIAL=$(echo "${B2_CORPUS:?}"/games/1146-*/1ST_READ.BIN) PYTHONDONTWRITEBYTECODE=1
bash "$STUDY/build_link.sh"
{ echo "== twin_pad.py"; python3 "$STUDY/twin_pad.py"; echo "== twin_serial.py"; python3 "$STUDY/twin_serial.py"; } > "$O"
rm -rf "${T:?}/tree" "${T:?}/lib"
