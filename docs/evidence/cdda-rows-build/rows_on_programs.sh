#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The reader's lists on every boot program of the corpus, read in place: rows_on_programs.c, compiled with the switches that
# the build gave the reader's start-up part, then K-UI's choice of a reader for every disc: reader_choice.c.
# usage, from the tree: B2_CORPUS=<bundle> rows_on_programs.sh BUILD_LOG OLD_TRIALS.inc
#   BUILD_LOG: the output of build.sh. OLD_TRIALS.inc: src/apps/games_cdda_trials.inc before the routes (git show).
set -e
H=$(cd "$(dirname "$0")" && pwd); L=$(readlink -f "$1"); OLD=$(readlink -f "$2"); W=$(mktemp -d); trap 'rm -rf "${W:?}"' EXIT
D=$(sed ':a;/\\$/{N;s/\\\n//;ba}' "$L" | grep -E ' -c src/loader/vmu_native_heap_probe_stage\.c ' | head -1 | tr ' ' '\n' | grep -E '^-DKUI_(GAME|LOW|NATIVE)_[A-Z0-9_]*=' | tr '\n' ' ')
test -n "$D"
cc -std=c11 -O2 -w $D -DKUI_NATIVE_EXIT_RULES=1 -I include "$H/rows_on_programs.c" src/core/hash.c src/core/data.c -o "$W/rows"
python3 -I - docs/evidence/cdda-b2-study-2026-12-05 > "$W/list" <<'P'
import sys; sys.path.insert(0, sys.argv[1]); import corpus
c = corpus.load()
print('\n'.join('%s\n%s\n%s/IP.BIN' % (i.split('-')[0], c[i]['path'], c[i]['dir']) for i in sorted(c)))
P
xargs -d '\n' "$W/rows" < "$W/list"
for t in old new; do [ $t = old ] && I=$OLD || I=$PWD/src/apps/games_cdda_trials.inc
  cc -std=c11 -O1 -w -DTRIALS="\"$I\"" -DKUI_NATIVE_VIVA_STACK=1 -DKUI_NATIVE_B1_ARENA=1 -DKUI_NATIVE_PD202=1 -I include "$H/reader_choice.c" src/core/{game_metadata,japanese_text}.c \
    -o "$W/$t"
  awk 'NR%3!=2' "$W/list" | xargs -d '\n' "$W/$t" > "$W/$t.txt"
done
echo "K-UI's own readers for named discs: $(grep -vc ' - ' "$W/old.txt") discs before the routes, $(grep -vc ' - ' "$W/new.txt") with them, of $(wc -l < "$W/new.txt")."
echo "Every disc whose choice changed (a disc without a named reader takes the everyday one, or the CART or Expendable one by its size and CRC-32):"
diff "$W/old.txt" "$W/new.txt" | grep '^[<>]' || true
echo "Jet Coaster Dream and L.O.L.:"; grep -E '^(606|662) ' "$W/new.txt"
