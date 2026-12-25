#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Check 8 (docs/cdda-b1-build-spec.md 5): the corpus through K-UI's launch check, with
# ../cdda-cl-batch2-failure/real_route_prod.sh as it is, or with round B1's route flag set (B1_ROUTE=1).
# usage: B2_CORPUS=... [B1_ROUTE=1] routes.sh TREE MAKELOG MODULE OUT.jsonl [ID...]   (no ID: all 426)
#   MAKELOG: K-UI's make log (or make -n output) of TREE.
set -e
H=$(cd "$(dirname "$0")" && pwd); EV=$(dirname "$H"); T=$(mktemp -d); trap 'rm -rf "${T:?}"' EXIT
cp "$EV/cdda-cl-batch2-failure/real_route_prod.sh" "$T/"
cat > "$T/make_real_route.py" <<P
import os, subprocess, sys
subprocess.run([sys.executable, '-I', '$EV/cdda-cl-batch2-failure/make_real_route.py', *sys.argv[1:]], check=True)
if '${B1_ROUTE:-}':
    s = open(sys.argv[3]).read(); old = '    vmu_route=getenv("VMU")'
    assert s.count(old) == 1
    open(sys.argv[3], 'w').write(s.replace(old, '    native_cache_b1_route=true;\n' + old))
P
TREE=$1 ML=$2 MODULE=$3 OUT=$4; shift 4
[ $# -gt 0 ] || set -- $(python3 -I -c "
import sys;sys.path.insert(0,sys.argv[1]);import corpus
print(*[c['id'].split('-')[0] for c in corpus.load().values()])" "$EV/cdda-b2-study-2026-12-05")
REPO_TREE=$(git -C "$H" rev-parse --show-toplevel) KUI_MASK=0x37ff bash "$T/real_route_prod.sh" "$TREE" "$ML" "$MODULE" "$OUT" "$@"
