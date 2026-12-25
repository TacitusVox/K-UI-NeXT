#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Compiles the objects that the proposed source changes, for the console, with the reader's and with K-UI's own flags
# (-Werror among them), without and with the proposed switches. Nothing is linked: no reader and no K-UI come out of it.
# usage: compile_check.sh SCRATCH READER_BUILD     called by trial.sh, which makes the tree and deletes it at its end
#   SCRATCH: trial.sh's folder (its tree/ and today.log). READER_BUILD: the build folder of any finished CD music
#   reader; the stage's object needs its generated headers and embeds its worker files. It is only read.
set -e
H=$(cd "$(dirname "$0")" && pwd); R=$(git -C "$H" rev-parse --show-toplevel)
S=$(readlink -f "$1"); Y=$(readlink -f "$2"); T=$S/tree; W=$(mktemp -d); trap 'rm -rf "${W:?}"' EXIT
cd "$T"; source .deps/kos/environ.sh >/dev/null 2>&1 || true; export PATH=$T/.deps/sh-elf/bin:$PATH
test -e resources || ln -s "$R/resources" resources
mkdir -p "$W/b"; cp "$Y"/*.h "$Y"/*.bin "$Y"/*.reloc "$W/b/"
# The standard recipe with TOY_DIRECT_TAIL=1, printed by make -n (the switches of cdda-run-fix/build.sh).
make -n -f Makefile.vmu-native-toy-suite-sci3-test $(cat "$R/docs/evidence/cdda-edc-study-2026-12-05/switches.txt") \
  TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 \
  TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 \
  TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 \
  TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1 $(cat "$R/docs/evidence/cdda-run-fix/recipes/standard") \
  TOY_DIRECT_TAIL=1 BUILD_ID=000000000000 BUILD="$W/b" KUI_SCI3=1 KUI_CDDA_RUN=1 "$W/b/retail-toy-test-105.kui" 2>/dev/null |
  sed -e ':a' -e '/\\$/N; s/\\\n/ /; ta' > "$W/reader.log"
sed -e ':a' -e '/\\$/N; s/\\\n/ /; ta' "$S/today.log" > "$W/kui.log"
one() { # NAME LOG SOURCE SED FLAGS
  local line; line=$(grep -- " -c $3 " "$W/$2" | head -1 | sed -E "s# -o [^ ]+# -o $W/$1.o#; s# -MMD| -MP##g; s# -MF [^ ]+##; $4")
  test -n "$line" || { echo "no line for $3" >&2; return 1; }
  if nice bash -c "$line $5" > "$W/$1.txt" 2>&1; then echo "$1: compiles, $(sh-elf-size "$W/$1.o" | awk 'NR==2 {print $1" bytes of code and data, "$3" of zeroed memory"}')"
  else echo "$1: FAILS"; sed -e "s#$W/##g" "$W/$1.txt" | head -5; fi
}
F=-DKUI_NATIVE_LARGE_FIT=1; O=-DKUI_GAME_MEMORY_FIT_OWN_SIZE=1; G=src/loader/vmu_native_heap_probe_stage.c
echo "== the reader's stage"
one stage-standard reader.log $G 's# -DKUI_NATIVE_DIRECT_TAIL=1##' ""
one stage-direct-tail reader.log $G 's#^##' ""
one stage-proposed reader.log $G 's#^##' "$F $O"
echo "== K-UI (the new rows of games_native_large_rows.inc are in both)"
for s in src/apps/games_retail.c src/core/vmu_native_program.c; do n=$(basename $s .c)
  one "$n-without" kui.log $s 's#^##' ""; one "$n-proposed" kui.log $s 's#^##' "$F"; done
