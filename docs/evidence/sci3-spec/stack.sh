#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Stack figures of each delivered reader and of the same reader with the SCI3
# reference sketch linked in. Prototype evidence: counts from the compiler's
# reports, nothing here runs.
#
#   stack.sh <repository with the readers built> <sizes.sh output directory>
#
# Run sizes.sh first: it leaves each sketch reader, with its call graph and
# stack report, in its output directory.
set -eu
REPO=$(cd "$1" && pwd); OUT=$(cd "$2" && pwd)
HERE=$(cd "$(dirname "$0")" && pwd)
BG=$REPO/build/native-background-compact
status=0
walk() { # label, delivered reader, sketch row
    echo "== $1"
    python3 "$HERE/stack_gate.py" "$REPO" "$2.ltrans0.ltrans.ci" "$OUT/$3/reader.elf.ltrans0.ltrans.ci" || status=1
}
echo "-- Background readers: tools/check_retail_stack.py's walk --"
walk "Background New" "$BG/resident-sci.elf" Background_New
walk "Background Legacy" "$BG/resident-legacy.elf" Background_Legacy
walk "Background New, no virtual VMU" "$REPO/build/native-standalone-general/resident-sci.elf" Background_New__no_virtual_VMU
walk "Plain Background" "$REPO/build/retail/resident-scia.elf" Plain_Background
echo "-- Standard readers: each one's own gate measure --"
LITE=$REPO/build/native-vmu-lite-paced-sci/resident-sci.elf
python3 "$HERE/stack_standard.py" "$REPO" "Standard, Virtual VMU On" "$LITE.ltrans0.ltrans.su" \
    "$OUT/Standard__Virtual_VMU_On/reader.elf.ltrans0.ltrans.su" "$LITE.ltrans0.ltrans.ci" \
    "$OUT/Standard__Virtual_VMU_On/reader.elf.ltrans0.ltrans.ci" || status=1
python3 "$HERE/stack_standard.py" "$REPO" "Standard, Virtual VMU Off" \
    "$REPO/build/retail/resident-sci.elf.ltrans0.ltrans.su" \
    "$OUT/Standard__Virtual_VMU_Off/reader.elf.ltrans0.ltrans.su" || status=1
echo "-- lent functions: their depth on the borrower's stack (reported, not judged) --"
lent() { # label, delivered reader, sketch row, functions...
    label=$1; old=$2; row=$3; shift 3
    python3 "$HERE/lent_depth.py" "$label" "$old.ltrans0.ltrans.ci" "$OUT/$row/reader.elf.ltrans0.ltrans.ci" "$@" || status=1
}
lent "Background New" "$BG/resident-sci.elf" Background_New kui_sci_sd_acquire kui_sci_sd_release select_card transfer loan_ticks
lent "Background Legacy" "$BG/resident-legacy.elf" Background_Legacy kui_sci_sd_acquire kui_sci_sd_release select_card transfer loan_ticks
lent "Standard, Virtual VMU On" "$LITE" Standard__Virtual_VMU_On kui_sci_sd_acquire kui_sci_sd_release select_card transfer ticks transfer_block
exit $status
