#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# K-UI's own launch check (../cdda-cl-batch2-failure/real_route_prod.sh, per-object switches) with one more field: whether
# it names the standalone New reader as the candidate, which is what sends a refused program to that reader with CD music
# Off and New (X). usage: B2_CORPUS=... REPO_TREE=... route.sh TREE MAKELOG MODULE OUT.jsonl ID...
set -e
H=$(cd "$(dirname "$0")" && pwd);P=$H/../cdda-cl-batch2-failure;D=$(mktemp -d);trap 'rm -rf "${D:?}"' EXIT
cp "$P/make_real_route.py" "$D/"
python3 -I - "$P/real_route_prod.sh" "$D/run.sh" <<'E'
import sys
s=open(sys.argv[1]).read();a='flags() {'
assert s.count(a)==1
s=s.replace(a,'''python3 -I - "$W/route.c" <<'Q'
import sys
t=open(sys.argv[1]).read();a='    if(pending) {char k[65];'
assert t.count(a)==1
open(sys.argv[1],'w').write(t.replace(a,'    printf(",\\\\"standalone\\\\":%s",standalone?"true":"false");\\n'+a))
Q
'''+a)
open(sys.argv[2],'w').write(s)
E
KUI_MASK=${KUI_MASK:-0x37ff} bash "$D/run.sh" "$@"
