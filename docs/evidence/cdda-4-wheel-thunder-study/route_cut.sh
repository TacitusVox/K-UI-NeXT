#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# K-UI's own launch check (../cdda-cl-batch2-failure/real_route_prod.sh, per-object switches) with CUT=BYTES: the program's last
# BYTES are left off, as the page's short start hands it over. Without CUT it is that script unchanged.
# usage: B2_CORPUS=... REPO_TREE=... [CUT=32768] route_cut.sh TREE MAKELOG MODULE OUT.jsonl ID...
set -e
P=${REPO_TREE:?}/docs/evidence/cdda-cl-batch2-failure;D=$(mktemp -d);trap 'rm -rf "${D:?}"' EXIT
cat > "$D/make_real_route.py" <<Q
import os, subprocess, sys
subprocess.run([sys.executable, '-I', '$P/make_real_route.py', *sys.argv[1:]], check=True)
s = open(sys.argv[3]).read()
old = 'fseek(p,0,SEEK_END);long length=ftell(p);rewind(p);'
assert s.count(old) == 1
s = s.replace(old, old + 'if(getenv("CUT"))length-=strtol(getenv("CUT"),NULL,10);')
open(sys.argv[3], 'w').write(s)
Q
cp "$P/real_route_prod.sh" "$D/run.sh"
new=src/core/vmu_native_discovery_pd202.c   # in the source since 25 December 2026; that script does not know it
[ ! -f "$1/$new" ] || sed -i "s|^SRC=\"\$SRC src/core/native_scan_index.c|SRC=\"\$SRC $new src/core/native_scan_index.c|" "$D/run.sh"
KUI_MASK=${KUI_MASK:-0x37ff} bash "$D/run.sh" "$@"
