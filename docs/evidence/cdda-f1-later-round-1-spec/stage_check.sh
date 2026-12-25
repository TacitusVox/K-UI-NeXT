#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds, round 1 spec, check 6 prototype: K-UI's records for the named programs (the prototype K-UI in
# K_TREE, MODULE's word) through stage_check.c built in R_TREE (ZT=1: with the prototype's KUI_NATIVE_ZERO_TAIL).
# Each ID comes with the stack pointer the start-up model gives at its first heap call (0: none).
# usage: B2_CORPUS=... [ZT=1] stage_check.sh K_TREE R_TREE MODULE.kui ID:SP...
set -e
E=$(cd "$(dirname "$0")" && pwd)
KT=$(readlink -f "$1"); RT=$(readlink -f "$2"); MODULE=$(readlink -f "$3"); shift 3
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
ids=(); sps=(); for a in "$@"; do ids+=("${a%%:*}"); sps+=("${a##*:}"); done
bash "$E/dump_records.sh" "$KT" "$MODULE" "$W/r" "${ids[@]}"
bash "$E/build_stage_check.sh" "$RT" "$W/stage_check"
# the dump lists programs in corpus order; take each one's stack pointer by its id
n=0
while IFS="$(printf '\t')" read -r id path; do
    n=$((n+1)); sp=0
    for k in "${!ids[@]}"; do [ "${ids[$k]}" = "${id%%-*}" ] && sp=${sps[$k]}; done
    printf '%s K-UI %s; stage ' "${id%%-*}" "$(sed -n ${n}p "$W/r/rows.jsonl" | python3 -I -c 'import json,sys;r=json.load(sys.stdin);print(r["result"]+(" replayed_prefix "+str(r["replayed_prefix"]) if "replayed_prefix" in r else ""))')"
    if [ -f "$W/r/rec.$n" ]; then "$W/stage_check" "$path" "$W/r/rec.$n" "$sp" 8CED6388 || true; else echo "no record"; fi
done < "$W/r/paths.tsv"
