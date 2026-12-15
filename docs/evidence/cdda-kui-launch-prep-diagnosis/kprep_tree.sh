#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The discovery breakdown (outputs/discovery-breakdown.txt): after kprep_run.sh has built WORK/count, run one first
# launch of program ID under callgrind and print the call tree around discover, startup_p2, early_p2_call_sites and
# layout_from_bound, then the inclusive count of each pass called from layout_from_bound. Counts only.
# usage: B2_CORPUS=... kprep_tree.sh WORK ID
set -e
WORK=$(readlink -f "$1"); ID=$2
H=$(cd "$(dirname "$0")" && pwd); R=$(git -C "$H" rev-parse --show-toplevel)
MODULE=$R/docs/evidence/cdda-disc-check-a1/retail-native-cdda-75805fbde542.kui
P=$(grep "^$ID-" "$WORK/paths.tsv" | cut -f2)
valgrind --tool=callgrind --callgrind-out-file="$WORK/cg-$ID.out" "$WORK/count" "$MODULE" "$ID" "$P" >/dev/null 2>&1
callgrind_annotate --inclusive=yes --tree=both --threshold=99.9 "$WORK/cg-$ID.out" 2>/dev/null |
  sed 's#[^ ]*/src/core/##g; s#\[[^]]*\]##g' > "$WORK/tree-$ID.txt"
callgrind_annotate --auto=yes "$WORK/cg-$ID.out" 2>/dev/null > "$WORK/ann-$ID.txt"
echo "######## $ID"
for fn in vmu_native_resolution_cache.c:discover vmu_native_discovery.c:startup_p2.constprop.0 \
          vmu_native_discovery.c:early_p2_call_sites vmu_native_layout.c:layout_from_bound; do
  awk -v f="$fn" 'BEGIN{RS=""} ($0 ~ ("\\*  " f " *\n")) || ($0 ~ ("\\*  " f " *$")) {print; print ""; exit}' "$WORK/tree-$ID.txt" | sed 's/  */ /g'
done
echo "## call sites in layout_from_bound (inclusive Ir per call)"
s=$(grep -n "Auto-annotated source: .*vmu_native_layout.c" "$WORK/ann-$ID.txt" | cut -d: -f1)
awk -v s="$s" 'NR>s' "$WORK/ann-$ID.txt" | awk '/static bool layout_from_bound/{p=1} p' |
  grep -E "=> .*(uniform_from_bound|variable_from_bound|early_p2_layout_call_valid)" | sed 's#[^ ]*/src/core/##; s/  */ /g' | head -12
CG="cg-$ID.out"; rm -rf "${WORK:?}/${CG:?}"
