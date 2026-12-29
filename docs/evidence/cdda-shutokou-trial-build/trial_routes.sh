#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# trial_routes.py on a scratch copy of HEAD. usage, from the tree: trial_routes.sh READER.kui SCRATCH OUT.jsonl
set -e; [ ! -e "$2/tree" ] || { echo "SCRATCH is not empty"; exit 2; }
H=$(cd "$(dirname "$0")" && pwd); K=$(readlink -f "$1"); mkdir -p "$2/tree"; T=$(readlink -f "$2"); O=$(readlink -f "$3")
git archive HEAD $(git ls-tree --name-only HEAD | grep -v '^docs$') | tar -x -C "$T/tree"
ln -s "$(readlink -f .deps)" "$T/tree/.deps"
patch -s -p1 --no-backup-if-mismatch -d "$T/tree" < docs/evidence/cdda-run-readers/scripts/trial-override.patch
make -n -B -f Makefile.dc BUILD_ID=000000000000 KUI_SMASH_LAUNCH_TIMING=1 build/dc/src/apps/games_retail.o > "$T/makelog"
python3 -I "$H/trial_routes.py" "$T/tree" "$T/makelog" "$T/out" "$K"
cp "$T/out/trial-route.jsonl" "$O"
rm -rf "${T:?}/tree"
