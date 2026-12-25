#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The CD music study of SCI2 (docs/cdda-sci2-study.md): every host step, in order. Writes only under SCRATCH
# and into this folder's outputs/. Nothing runs on a console; no source, recipe or reader in the repository
# changes. usage: run.sh REPO SCRATCH   (REPO: this repository; SCRATCH: an empty folder outside it)
set -e
R=$(cd "${1:?repository}" && pwd); T=${2:?scratch folder}; E=$R/docs/evidence/cdda-sci2-study; O=$E/outputs
mkdir -p "$T" "$O"
# 1. Every console report's slots, their totals by the rule after a lost byte, and the figures derived.
python3 -I "$E/slots.py" "$R" > "$O/slots.tsv"
python3 -I "$E/summary.py" "$O/slots.tsv" > "$O/summary.txt"
python3 -I "$E/timing.py" "$O/slots.tsv" > "$O/timing.txt"
# 2. The delivered CD music reader S5 (713ffc33dbcf) rebuilt from its own source by its round's script, then
#    its free room and what its card code is made of. The script was committed after 713ffc33, so it runs from
#    this tree against the archive. GIT_DIR only lets tools/record_build.py name a commit outside a checkout;
#    it does not reach the reader's bytes (the hash below is the delivered one).
mkdir -p "$T/s5tree"; git -C "$R" archive 713ffc33dbcf | tar -x -C "$T/s5tree"
ln -sfn "$R/.deps" "$T/s5tree/.deps"
(cd "$T/s5tree" && REPO="$T/s5tree" GIT_DIR="$R/.git" \
  bash "$R/docs/evidence/cdda-s5-cached-route-bind/build.sh" new 713ffc33dbcf) > "$T/s5-build.log" 2>&1
grep -E '^PASS|"(build|payload_bytes|crc32)"|^[0-9a-f]{64}  ' "$T/s5-build.log" | tail -n 5 > "$O/s5-rebuild.txt"
bash "$E/s5_room.sh" "$T/s5tree/build/s5-new" > "$O/s5-room.txt"
# 3. SCI2's read path compiled and linked for the SH-4 at -Os and -O2.
bash "$E/sci2_size.sh" "$R" "$T/sci2size" > "$O/sci2-size.txt"
