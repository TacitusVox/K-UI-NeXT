#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1's later kinds, round 3 spec: the record step of F-1's review for the late-route programs. K-UI's records for
# the named programs, written by the prototype K-UI in K_TREE (round 1's dump_records.sh with EXTRA_DEF added to its
# switches) for MODULE's word, through round 1's stage_check.c built in R_TREE with ZT=1: the extent, the zero-tail
# selection, the record replay, the release head, the SDK coherence, the bottom placement against a stage that ends
# at STAGE_END, and the installers' stack rule for the stack pointer the start-up model gives at the heap call.
# usage: B2_CORPUS=... EXTRA_DEF=... stage_late.sh K_TREE R_TREE MODULE.kui STAGE_END ID:SP...
set -e
E=$(cd "$(dirname "$0")" && pwd); R1=$E/../cdda-f1-later-round-1-spec
KT=$(readlink -f "$1"); RT=$(readlink -f "$2"); MODULE=$(readlink -f "$3"); END=$4; shift 4
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
ids=(); sps=(); for a in "$@"; do ids+=("${a%%:*}"); sps+=("${a##*:}"); done
python3 -I - "$R1/dump_records.sh" "$W/dump_records.sh" "$R1" <<'PY'
import sys
s = open(sys.argv[1]).read()
old = 'E=$(cd "$(dirname "$0")" && pwd)\n'
assert s.count(old) == 1
s = s.replace(old, 'E=%s\n' % sys.argv[3])
old = '-DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_ZERO_TAIL_ALLOWED=1"\n'
assert s.count(old) == 1
s = s.replace(old, '-DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_ZERO_TAIL_ALLOWED=1 ${EXTRA_DEF:-}"\n')
open(sys.argv[2], 'w').write(s)
PY
bash "$W/dump_records.sh" "$KT" "$MODULE" "$W/r" "${ids[@]}"
ZT=1 bash "$R1/build_stage_check.sh" "$RT" "$W/stage_check"
n=0
while IFS="$(printf '\t')" read -r id path; do
    n=$((n+1)); sp=0
    for k in "${!ids[@]}"; do [ "${ids[$k]}" = "${id%%-*}" ] && sp=${sps[$k]}; done
    printf '%s K-UI %s; stage ' "${id%%-*}" "$(sed -n ${n}p "$W/r/rows.jsonl" | python3 -I -c 'import json,sys;r=json.load(sys.stdin);print(r["result"]+(" replayed_prefix "+str(r["replayed_prefix"]) if "replayed_prefix" in r else ""))')"
    if [ -f "$W/r/rec.$n" ]; then "$W/stage_check" "$path" "$W/r/rec.$n" "$sp" "$END" || true; else echo "no record"; fi
done < "$W/r/paths.tsv"
