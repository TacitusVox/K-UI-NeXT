#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# K-UI's own launch check for named programs: ../cdda-cl-batch2-failure/real_route_prod.sh, with these changes as
# environment variables. A copy of the route is patched in a temporary folder; no source file changes.
#   EXP_ROUTE=1       the Expendable reader's route (native_cache_exp_route) and its 0x37000 lease
#   BOOT_LIMIT=N      K-UI's room for a whole program: a larger one is refused and read in pieces (../cdda-sg2-round-1)
#   REPO=DIR          the tree whose docs/evidence scripts are used, when TREE is a copy of the source only
#   DUMP=DIR          the records left on the model card go to DIR/ID/
# usage: B2_CORPUS=... [EXP_ROUTE=1] [BOOT_LIMIT=7704576] route.sh TREE MAKELOG MODULE OUT.jsonl ID...
#   MAKELOG: K-UI's make log, or "make -n -B -f Makefile.dc BUILD_ID=000000000000 OBJECTS" (README.md)
set -e
H=$(cd "$(dirname "$0")" && pwd); TREE=$(readlink -f "$1"); ML=$(readlink -f "$2"); MODULE=$(readlink -f "$3")
OUT=$(readlink -f "$4"); shift 4
REPO=$(readlink -f "${REPO:-$TREE}"); EV=$REPO/docs/evidence; T=$(mktemp -d); trap 'rm -rf "${T:?}"' EXIT
cat > "$T/make_real_route.py" <<P
import os, subprocess, sys
subprocess.run([sys.executable, '-I', '$EV/cdda-cl-batch2-failure/make_real_route.py', *sys.argv[1:]], check=True)
out = sys.argv[3]; s = open(out).read()
def sub(old, new):
    global s
    assert s.count(old) == 1, old
    s = s.replace(old, new)
if '${EXP_ROUTE:-}':
    sub('    vmu_route=getenv("VMU")', '    native_cache_exp_route=true;\n    vmu_route=getenv("VMU")')
    sub('if(caps!=1u || lease!=KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES) return 3;',
        'if(caps!=1u || lease!=0x37000u) return 3;')
open(out, 'w').write(s)
if '${BOOT_LIMIT:-}':
    subprocess.run([sys.executable, '-I', '$EV/cdda-sg2-round-1/make_limit_route.py', out, out + '.l'], check=True)
    os.replace(out + '.l', out)
P
sed -e 's|\$RF -I include|$RF ${LIMIT_FLAG:-} -I include|' "$EV/cdda-cl-batch2-failure/real_route_prod.sh" > "$T/real_route_prod.sh"
grep -q LIMIT_FLAG "$T/real_route_prod.sh"
# Cleopatra Fortune's reader added a source file: with it where the tree has it, as in ../cdda-cleopatra-build/routes.sh.
new=src/core/vmu_native_discovery_pd202.c
if [ -f "$TREE/$new" ]; then
  sed -i "s|^SRC=\"\$SRC src/core/native_scan_index.c|SRC=\"\$SRC $new src/core/native_scan_index.c|" "$T/real_route_prod.sh"
  grep -q "$new" "$T/real_route_prod.sh"
fi
[ -z "${BOOT_LIMIT:-}" ] || export LIMIT_FLAG=-DKUI_NATIVE_CACHE_BOOT_ALLOC=route_limit_alloc BOOT_LIMIT
REPO_TREE=$REPO KUI_MASK=0x37ff bash "$T/real_route_prod.sh" "$TREE" "$ML" "$MODULE" "$OUT" "$@"
