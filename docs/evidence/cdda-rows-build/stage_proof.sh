#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The stage's answer to K-UI's records of the five larger programs: ../cdda-large-programs-study/{record,stage_proof}.sh on this
# tree, with this reader's stage end (8CED8408, tests/test_stage_memory_fit.py) in place of the everyday reader's.
# usage, from the tree: B2_CORPUS=<bundle> stage_proof.sh SCRATCH   (the stack addresses are the study's, outputs/stage-proof.txt)
set -eo pipefail
V=$PWD/docs/evidence/cdda-large-programs-study; S=$(mkdir -p "$1/w" && readlink -f "$1")
WIRE_OUT=$S/w bash $V/record.sh . "$S" "581 6" "582 6" "662 0" "1098 6" "424 6" > "$S/records.txt"
sed "s#8CED7E48#8CED8408#; s#\$(cd \"\$(dirname \"\$0\")\" && pwd)#$V#" $V/stage_proof.sh > "$S/stage_proof.sh"
grep -q "for end in 8CED8408" "$S/stage_proof.sh"
bash "$S/stage_proof.sh" . "$S/w" 581:8C00F3C4 582:8C00F3C4 662:8C00F3A0 1098:8C00F3C4 424:8C00F3BC
