#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Runs play2_toc.c with the switches of the standard CD music reader (../cdda-run-fix), on Guilty Gear X's own track table.
# usage: play2_toc.sh CORPUS SCRATCH > play2_toc.txt      (the disc's folder is read in place)
set -euo pipefail
C=$1; O=$(mkdir -p "$2" && readlink -f "$2"); H=$(cd "$(dirname "$0")" && pwd); T=$(cd "$H/../../.." && pwd); cd "$T"
export PATH=$T/.deps/sh-elf/bin:$PATH PYTHONDONTWRITEBYTECODE=1
make -n -f Makefile.vmu-native-toy-suite-sci3-test $(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt) \
  TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 \
  TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 \
  TOY_ROUTE_REBIND=1 TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1 $(cat docs/evidence/cdda-run-fix/recipes/standard) \
  BUILD_ID=study BUILD="$O" KUI_SCI3=1 KUI_CDDA_RUN=1 toy-cdda-drive-host-test > "$O/lines.txt"
python3 -I - "$O/lines.txt" "$H" "$O" <<'P' > "$O/build.sh"
import re,sys
t=open(sys.argv[1]).read().replace("\\\n"," ")
l=[x for x in t.splitlines() if "tests/test_toy_cdda_drive.c" in x and " -o " in x]
assert len(l)==1
print(l[0].replace("tests/test_toy_cdda_drive.c",sys.argv[2]+"/play2_toc.c -Itests -Wno-error -Wno-unused-function -w").replace(sys.argv[3]+"/test-toy-cdda-drive",sys.argv[3]+"/play2_toc"))
P
bash "$O/build.sh"
python3 -I - "$C/games/524-T-2402M-GUILTY-GEAR-X/startup-info.json" <<'P' > "$O/tracks.txt"
import json,sys
for t in json.load(open(sys.argv[1]))["tracks"]: print(t["start_lba"],t["end_lba"],t["control"])
P
ASAN_OPTIONS=detect_leaks=0 "$O/play2_toc" "$O/tracks.txt"
