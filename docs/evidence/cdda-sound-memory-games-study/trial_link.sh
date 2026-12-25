#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The two trial links of results/trial-link.txt, in a patched copy of TREE under WORK. Not for a console.
#   WORK/b  link B: kit I's recipe + TOY_HEAP_DIRECT + TOY_GD_STOP_PAGE + the three switches of reader-switches.patch
#   WORK/a  link A: kit I's recipe + TOY_HEAP_DIRECT, from the same patched copy, its three switches off
# The rows hold old halfwords of the owner's programs: keep WORK outside the repository and delete it afterwards.
# usage: B2_CORPUS=... trial_link.sh TREE WORK     (TREE: a checkout with .deps; under a minute for both)
set -euo pipefail
H=$(cd "$(dirname "$0")" && pwd); T=$(readlink -f "$1"); mkdir -p "$2"; W=$(readlink -f "$2"); D=$W/tree; mkdir "$D"
for x in "$T"/* "$T/.deps"; do
  case ${x##*/} in
    Makefile*|src|include|tools|config) cp -r "$x" "$D/" ;;
    *) ln -s "$(readlink -f "$x")" "$D/${x##*/}" ;;
  esac
done
patch -s -p1 -d "$D" < "$H/reader-switches.patch"
python3 -I "$H/read_rows.py" --rows "$W/rows.inc" > "$W/rows.txt"; cmp "$W/rows.txt" "$H/results/rows.txt"
python3 -I - "$W/rows.inc" "$D/include/kui/game_memory_fit_catalog.inc" <<'P'
import re, sys
lists = re.findall(r"kui_game_vga_edit (\w+)\[\] = \{\n(.*?)\n\};", open(sys.argv[1]).read(), re.S)
text = open(sys.argv[2]).read()
for name, body in lists:
    text, n = re.subn(r"(%s\[\] = \{\n) *//?\* \d+ rows written by [^\n]*" % name, lambda m: m.group(1) + body, text)
    assert n == 1, name
open(sys.argv[2], "w").write(text)
P
export GIT_DIR GIT_WORK_TREE=$D GIT_OPTIONAL_LOCKS=0; GIT_DIR=$(git -C "$T" rev-parse --absolute-git-dir)
cd "$D"; set +u; source .deps/kos/environ.sh > /dev/null 2>&1 || true; set -u
export PATH=$D/.deps/sh-elf/bin:$PATH PYTHONDONTWRITEBYTECODE=1
link() {
  local out=$W/$1; shift
  nice make -j2 -f Makefile.vmu-native-toy-suite-sci3-test $(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt) \
    TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 \
    TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 \
    TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 \
    TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1 $(cat docs/evidence/cdda-run-fix/recipes/i) TOY_HEAP_DIRECT=1 "$@" \
    BUILD_ID=000000000000 BUILD="$out" KUI_SCI3=1 KUI_CDDA_RUN=1 "$out/retail-toy-test-105.kui" > "$out.log" 2>&1
}
link b TOY_GD_STOP_PAGE=1 TOY_MEMORY_FIT_OWN_SIZE=1 TOY_SOUND_ROWS=1 TOY_EXIT_PAGE=1
link a
for x in a b; do
  echo "link $x: $(stat -c %s "$W/$x/retail-toy-test-105.kui") bytes, payload CRC-32 $(python3 -I -c '
import sys, zlib
print("%08X" % zlib.crc32(open(sys.argv[1], "rb").read()[64:]))' "$W/$x/retail-toy-test-105.kui")"
done
