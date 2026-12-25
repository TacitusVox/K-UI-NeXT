#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Check 5 (docs/cdda-cleopatra-study.md 4.5): ../cdda-b1-build/routes.sh with this round's route flag (PD202_ROUTE=1) and
# with the new discovery file among the sources where the tree has it.
# usage: B2_CORPUS=... [B1_ROUTE=1] [PD202_ROUTE=1] routes.sh TREE MAKELOG MODULE OUT.jsonl [ID...]   (no ID: all 426)
#   MAKELOG: K-UI's make log (or make -n output) of TREE.
set -e
H=$(cd "$(dirname "$0")" && pwd); EV=$(dirname "$H"); T=$(mktemp -d); trap 'rm -rf "${T:?}"' EXIT
cp "$EV/cdda-cl-batch2-failure/real_route_prod.sh" "$T/"
new=src/core/vmu_native_discovery_pd202.c
if [ -f "$1/$new" ]; then
  [ "$(grep -c '^SRC="$SRC src/core/native_scan_index.c' "$T/real_route_prod.sh")" = 1 ]
  sed -i "s|^SRC=\"\$SRC src/core/native_scan_index.c|SRC=\"\$SRC $new src/core/native_scan_index.c|" "$T/real_route_prod.sh"
fi
cat > "$T/make_real_route.py" <<P
import subprocess, sys
subprocess.run([sys.executable, '-I', '$EV/cdda-cl-batch2-failure/make_real_route.py', *sys.argv[1:]], check=True)
for name, on in (('b1', '${B1_ROUTE:-}'), ('pd202', '${PD202_ROUTE:-}')):
    if on:
        s = open(sys.argv[3]).read(); old = '    vmu_route=getenv("VMU")'
        assert s.count(old) == 1
        open(sys.argv[3], 'w').write(s.replace(old, f'    native_cache_{name}_route=true;\n' + old))
P
TREE=$1 ML=$2 MODULE=$3 OUT=$4; shift 4
[ $# -gt 0 ] || set -- $(python3 -I -c "
import sys;sys.path.insert(0,sys.argv[1]);import corpus
print(*[c['id'].split('-')[0] for c in corpus.load().values()])" "$EV/cdda-b2-study-2026-12-05")
touch "$OUT"
REPO_TREE=$(git -C "$H" rev-parse --show-toplevel) KUI_MASK=0x37ff bash "$T/real_route_prod.sh" "$TREE" "$ML" "$MODULE" "$OUT" "$@"
