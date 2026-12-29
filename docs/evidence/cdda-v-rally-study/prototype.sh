#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# docs/cdda-v-rally-study.md 7: the build's source as a patch (vrally.patch), tried in a scratch copy of the tree.
# Nothing is built: tests on the host, and three compiles that check the syntax only.
# usage: prototype.sh CORPUS SCRATCH [REV] [HEADERS]
#   CORPUS holds games/ID-.../1ST_READ.BIN and IP.BIN (the owner's files, read in place).
#   SCRATCH is a new folder; it takes about 70 MB. Delete it afterwards.
#   REV is the commit the patch was made for (default 691b5806).
#   HEADERS is any older build folder of this reader line: the stage's syntax check needs its generated headers
#   (addresses only). Without it that check is left out.
set -eo pipefail
H=$(cd "$(dirname "$0")" && pwd); C=${1:?corpus}; S=${2:?scratch}; R=${3:-691b5806}; B=$4
REPO=$(git -C "$H" rev-parse --show-toplevel); T=$S/tree
test ! -e "$S" || { echo "$S exists"; exit 1; }
mkdir -p "$T"; S=$(cd "$S" && pwd); T=$S/tree
git -C "$REPO" archive "$R" src include tests tools config dependencies.json resources/updater-bindings \
  $(git -C "$REPO" ls-tree --name-only "$R" | grep '^Makefile') \
  docs/evidence/cdda-edc-study-2026-12-05/switches.txt docs/evidence/cdda-run-fix docs/evidence/cdda-b1-build \
  docs/evidence/cdda-s3-zero-tail-store-spec docs/evidence/cdda-yamazaki-build \
  docs/evidence/cdda-magforce-stack-2026-12-11 | tar x -C "$T"
ln -s "$(cd "$REPO" && cd "$(git rev-parse --git-common-dir)/.." && pwd)/.deps" "$T/.deps"
cd "$T"; mkdir "$S/old"
cp --parents src/core/vmu_native_heap.c include/kui/game_memory_fit_catalog.inc src/loader/vmu_native_heap_probe_stage.c \
  src/apps/games_cdda_trials.inc src/apps/games_retail.c "$S/old/"
GIT_CEILING_DIRECTORIES=$S git apply "$H/vrally.patch"
source .deps/kos/environ.sh >/dev/null 2>&1; export PATH=$T/.deps/sh-elf/bin:$PATH PYTHONDONTWRITEBYTECODE=1
file() { ls "$C"/games/$1-*/$2; }
for i in 1147 1322 1324 1358 1359 449; do printf '%s\t%s\n' $i "$(file $i 1ST_READ.BIN)"; done > "$S/six.tsv"
for i in 1314 1393; do printf '%s\t%s\n' $i "$(file $i 1ST_READ.BIN)"; done > "$S/two.tsv"; cat "$S/six.tsv" "$S/two.tsv" > "$S/eight.tsv"
last() { tail -n "$1" | cut -c1-230; }
echo "== the changed files without the lines behind the switch"
python3 -I - "$T" "$S/old" <<'PY'
import re, sys
from pathlib import Path
new, old = map(Path, sys.argv[1:])
for path in sorted(x.relative_to(old) for x in old.rglob('*') if x.is_file()):
    out, stack = [], []  # stack: True inside this switch's own block
    for line in (new / path).read_text().split('\n'):
        word = re.match(r'\s*#\s*(if|else|elif|endif)', line)
        own = line == '#if defined(KUI_NATIVE_VRALLY) && KUI_NATIVE_VRALLY'
        if own:
            stack.append('cut')
            continue
        if word and word[1] == 'if':
            stack.append('plain')
        elif word and stack and stack[-1] in ('cut', 'keep'):
            if word[1] == 'else':
                stack[-1] = 'keep'
                continue
            if word[1] == 'endif':
                stack.pop()
                continue
        elif word and word[1] == 'endif':
            stack.pop()
        if 'cut' not in stack:
            out.append(line)
    same = [x for x in out if x] == [x for x in (old / path).read_text().split('\n') if x]
    print(('the same as before: ' if same else 'DIFFERENT: ') + str(path))
PY
echo "== round B1's own tests on the patched copy"
python3 tests/test_native_b1_arena.py | last 4
W="-std=c11 -O1 -Wall -Wextra -Werror -DKUI_NATIVE_B1_ARENA=1 -Iinclude -Isrc/core"
X="tests/test_vmu_native_heap_b1_arena.c src/core/hash.c src/core/data.c src/core/native_scan_index.c"
cc $W $X -o "$S/table"; "$S/table" "$S/six.tsv" $(cut -f2 "$S/two.tsv")
python3 tests/test_native_b1_arena_route.py "$S/route6" "$S/six.tsv" | last 1
python3 tests/test_native_game_stack.py | last 1
echo "== the launcher's witness test, which holds a hash of the start-up part up to its check"
python3 tests/test_games_native_witness.py | last 1
echo "== the memory-fit tests of the readers before"
for x in "" --sg2 --viva --space-race --yamazaki; do python3 tests/test_game_memory_fit.py $x; done
echo "== the two programs"
cc -DKUI_NATIVE_VRALLY=1 $W $X -o "$S/table8"; "$S/table8" "$S/eight.tsv"
python3 tests/test_native_vrally.py $(for i in 1314 1393; do file $i 1ST_READ.BIN; file $i IP.BIN; done)
python3 tests/test_native_b1_arena_route.py --vrally "$S/route2" "$S/two.tsv" | last 30
python3 tests/test_games_native_b1_route.py "$S/eight.tsv" | last 13
echo "== syntax only"
for v in 1 0; do
  make -n -f Makefile.dc GUI_VRALLY=$v build/dc/src/apps/games_retail.o 2>/dev/null | grep '^kos-cc' |
    sed 's/ -MMD -MP//; s/ -c / -fsyntax-only -c /; s/ -o [^ ]*//' > "$S/one.sh"
  bash "$S/one.sh"; echo "K-UI's games_retail.c with GUI_VRALLY=$v: compiles"
done
if [ -n "$B" ]; then
  mkdir "$S/headers"; cp "$B"/*.h "$S/headers/"
  A=$(sed -n '/^make /,$p' docs/evidence/cdda-b1-build/build.sh | tr -d '\\' | grep -o 'TOY_[A-Z0-9_]*=[0-9]*' | tr '\n' ' ')
  make -n -f Makefile.vmu-native-toy-suite-sci3-test $(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt) $A \
    $(cat docs/evidence/cdda-b1-build/recipes/b1) TOY_VRALLY=1 BUILD_ID=000000000000 KUI_SCI3=1 KUI_CDDA_RUN=1 \
    BUILD="$S/none" "$S/none/retail-toy-test-105.kui" > "$S/lines"
  python3 -I - "$S" <<'PY'
import shlex, subprocess, sys
S = sys.argv[1]
lines = [x for x in open(S + '/lines').read().replace('\\\n', ' ').split('\n')
         if ' -c ' in x and 'src/loader/vmu_native_heap_probe_stage.c' in x]
assert len(lines) == 1 and '-DKUI_NATIVE_VRALLY=1' in lines[0]
words, out = shlex.split(lines[0]), []
while words:
    w = words.pop(0)
    if w == '-o':
        words.pop(0)
    elif w not in ('-c', '-MMD', '-MP') and not w.startswith(('-fstack-usage', '-fcallgraph')):
        out.append(w.replace(f'-I{S}/none', f'-I{S}/headers'))
subprocess.run([*out, '-fsyntax-only'], check=True)
print("the stage's one source file with the reader's full recipe and TOY_VRALLY=1: compiles")
PY
fi
