#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Check 7 for the programs of this round only (docs/cdda-sound-memory-games-study.md 8.8): the five discs' real programs
# through K-UI's launch check with this folder's reader file, and these five and Disney's two with the everyday reader on
# the tree before and after. The run over all 426 is routes_all.sh on the merged tree.
# usage: B2_CORPUS=... launch_check.sh BEFORE BEFORELOG AFTER AFTERLOG OUTDIR     (LOG: K-UI's make log of the tree)
set -e
H=$(cd "$(dirname "$0")" && pwd); E=$(dirname "$H"); R=$E/cdda-cleopatra-build/routes.sh; mkdir -p "$5"
STD=$E/cdda-run-fix/retail-native-cdda-1897440c59f4.kui
bash "$R" "$3" "$4" "$H"/retail-native-cdda-sm-*.kui "$5/sm.jsonl" 1018 1019 131 571 573
bash "$R" "$1" "$2" "$STD" "$5/std0.jsonl" 1018 1019 131 571 573 1432 1433
bash "$R" "$3" "$4" "$STD" "$5/std1.jsonl" 1018 1019 131 571 573 1432 1433
python3 -I "$H/launch_check.py" "$5"
