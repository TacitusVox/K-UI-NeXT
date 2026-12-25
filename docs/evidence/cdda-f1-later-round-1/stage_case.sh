#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1, commit 1's stage replay case (docs/cdda-f1-later-round-1-spec.md 4): the spec's
# stage_check.c (the reader stage's extent proof, the zero-tail selection, the replay, the release head, the
# coherence check, the placement and the stack rule, from the stage's own sources), built from TREE with the
# CD music reader's switches with and without KUI_NATIVE_ZERO_TAIL (the spec's build_stage_check.sh), on the
# prototype's record for Vigilante 8: Second Offense (PAL, 1399), read in place:
#   - with the switch the record replays over its prefix; without it the replay refuses it;
#   - one changed byte in the tail (in memory, FLIP_AT: the tail's byte 0x100) refuses the selection, and the
#     replay then refuses the record.
# usage: B2_CORPUS=... stage_case.sh TREE RECORD(1056 bytes: the record, then its pin)
set -e
E=$(cd "$(dirname "$0")" && pwd); SP=$E/../cdda-f1-later-round-1-spec
T=$(readlink -f "$1"); REC=$(readlink -f "$2")
X=${B2_CORPUS:?}/games/1399-T13002D-VIGILANTE-8-SECOND-OFFENSE/1ST_READ.BIN
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
# The spec's stage_check.c, with one addition: FLIP_AT=n changes the program's byte n in memory after loading.
python3 -I - "$SP/stage_check.c" "$W/stage_check.c" <<'PY'
import sys
s = open(sys.argv[1]).read()
old = "    fclose(p);\n    unsigned char rec[1056];"
assert s.count(old) == 1
s = s.replace(old, "    fclose(p);\n    if(getenv(\"FLIP_AT\")) boot[strtoul(getenv(\"FLIP_AT\"),NULL,0)]^=1u;\n    unsigned char rec[1056];")
open(sys.argv[2], 'w').write(s)
PY
mkdir -p "$W/e"; cp "$W/stage_check.c" "$W/e/stage_check.c"; cp "$SP/build_stage_check.sh" "$W/e/"
ZT=1 bash "$W/e/build_stage_check.sh" "$T" "$W/zt1"
ZT=0 bash "$W/e/build_stage_check.sh" "$T" "$W/zt0"
echo "record $(head -c 1024 "$REC" | sha256sum | cut -c1-64)"
echo "with the switch:              $("$W/zt1" "$X" "$REC" 8cffff8c 8ced6388 || true)"
echo "without the switch:           $("$W/zt0" "$X" "$REC" 8cffff8c 8ced6388 || true)"
echo "with it, tail byte 0x100 changed: $(FLIP_AT=$((3400128+0x100)) "$W/zt1" "$X" "$REC" 8cffff8c 8ced6388 || true)"
