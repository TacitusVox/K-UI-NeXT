#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# B1 lease-home study, as run. Host only. Reads the programs in place (python3 -I or the C harnesses); prints
# ids, sizes, hashes, addresses, flags and families, never program bytes.
# usage: B2_CORPUS=<corpus> RS=<folder with Rogue Spear's RELEASE.BIN and 1ST_READ.BIN> TREE=<worktree>
#        ML=<K-UI make log> STD=<standard CD music reader> OUT=<folder>
#        [INSTALLED=<the installed K-UI's route rows, std-426.jsonl>] bash run.sh
set -e
: "${B2_CORPUS:?}" "${RS:?}" "${TREE:?}" "${ML:?}" "${STD:?}" "${OUT:?}"
H=$(cd "$(dirname "$0")" && pwd); EV=$TREE/docs/evidence
IDS="1147 1322 1324 239 226 228 230 232 1358 1359 1314 1393 449"
paths() { python3 -I -c "
import sys;sys.path.insert(0,sys.argv[1]);import corpus
c=corpus.load();want=sys.argv[2:]
for i in sorted(c):
    if c[i]['id'].split('-')[0] in want: print(c[i]['id']+'\t'+c[i]['path'])" "$EV/cdda-b2-study-2026-12-05" $IDS; }
# 1. K-UI's production answer, first and repeat launch, with the standard reader (the triage's route).
REPO_TREE=$TREE KUI_MASK=0x37ff bash "$EV/cdda-cl-batch2-failure/real_route_prod.sh" "$TREE" "$ML" "$STD" \
  "$OUT/prod-std-b1.jsonl" $IDS
python3 -I -c "
import json,sys
for l in open(sys.argv[1]):
    d=json.loads(l);f=d['first'];r=d['repeat']
    print(d['id']+'\t'+f['result']+'\t'+r['result']+'\t'+' | '.join(f['lines']))" "$OUT/prod-std-b1.jsonl" > "$OUT/route-b1.tsv"
# 2. Each program's memory, from its own code.
python3 -I "$H/memory_facts.py" $IDS RS-RELEASE="$RS/RELEASE.BIN" RS-1ST_READ="$RS/1ST_READ.BIN" > "$OUT/memory-facts.txt"
python3 -I "$H/rs_heap.py" "$RS/RELEASE.BIN" > "$OUT/rs-heap.txt"
# 2b. The block-heap initializers it found, compared instruction by instruction.
python3 -I "$H/heapinit_cmp.py" "$OUT/memory-facts.txt" < <(paths) > "$OUT/heapinit-cmp.txt"
# 3. The standalone fallback's condition, with the K-UI build's switches for its source.
cd "$TREE"
F=$(grep -E " src/core/native_sdk_sci_family.c( |$)" "$ML" | head -1 | tr ' ' '\n' | grep -E '^-D' | grep -v KUI_BUILD_ID | tr '\n' ' ')
eval cc -std=c11 -O1 -w $F -I include "$H/sci_family.c" src/core/native_sdk_sci_family.c src/core/hash.c src/core/data.c \
  -o "$OUT/sci_family"
{ paths; printf 'RS-RELEASE\t%s\nRS-1ST_READ\t%s\n' "$RS/RELEASE.BIN" "$RS/1ST_READ.BIN"; } | "$OUT/sci_family" > "$OUT/sci-family.tsv"
# 4. The exits an arena lease would get: each pass with the submit window alone. Built as the gates are
#    (../cdda-group-e-round-3/build_gates.sh: its sources, its switches and games_retail.c's KUI_NATIVE switches).
SRC="src/core/vmu_native_program.c src/core/vmu_native_cache_seed.c src/core/vmu_native_resolution_cache.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c src/core/hash.c src/core/data.c src/core/native_scan_index.c"
EX=$(grep -E ' src/apps/games_retail.c( |$)' "$ML" | head -1 | tr ' ' '\n' | grep -E '^-DKUI_NATIVE' | grep -v ZERO_TAIL_MARKS | tr '\n' ' ')
DEF="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_ZERO_TAIL_ALLOWED=1 -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1 -DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1 $EX"
eval cc -std=c11 -O1 -g -w $DEF -I include "$H/b1_exits.c" $SRC -o "$OUT/b1_exits"
{ paths; printf 'RS-RELEASE\t%s\n' "$RS/RELEASE.BIN"; } | "$OUT/b1_exits" 37ff > "$OUT/arena-exits.jsonl"
rm -f "$OUT/sci_family" "$OUT/b1_exits"
# 5. How each program reaches the routine that makes its borrowed hardware-init call (both of Virtual-On's).
python3 -I -c "
import re,sys
paths=dict(l.rstrip('\\n').split('\\t') for l in sys.stdin if l.strip())
name=None
for line in open(sys.argv[1]):
    m=re.match(r'== (\\S+) ',line)
    if m: name=m.group(1);n=0;continue
    m=re.search(r'borrowed call: load ([0-9A-F]{8})',line)
    if m and name:
        n+=1;key=name.split('-')[0] if not name.startswith('RS-') else name
        print('%s%s=%s@%s'%(key,'' if n==1 else '-site%d'%n,paths[name],m.group(1)))
" "$OUT/memory-facts.txt" < <(paths; printf 'RS-RELEASE\t%s\nRS-1ST_READ\t%s\n' "$RS/RELEASE.BIN" "$RS/1ST_READ.BIN") \
  | grep -v '^RS-1ST_READ' | xargs python3 -I "$H/start_paths.py" > "$OUT/start-paths.txt"
# 6. The route rows against the installed K-UI's own run, if given.
if [ -n "${INSTALLED:-}" ]; then
  python3 -I "$H/compare_route.py" "$OUT/prod-std-b1.jsonl" "$INSTALLED" > "$OUT/route-vs-installed.txt"
fi
