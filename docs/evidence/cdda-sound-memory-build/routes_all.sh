#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Check 7 (docs/cdda-sound-memory-games-study.md 8.8), for the merged tree: ../cdda-cleopatra-build/routes_all.sh with the
# file of the sound-memory games. The corpus through K-UI's launch check on one tree, with that folder's routes.sh: all 426 on the standard reader, then each disc of the trial table on the reader file the
# table names there (the build ID with SCI3 and runs' fixes where the path takes one).
# usage: B2_CORPUS=... routes_all.sh TREE MAKELOG OUTDIR    (TREE holds the table; MAKELOG: K-UI's make log of TREE)
set -e
H=$(cd "$(dirname "$0")" && pwd); E=$(dirname "$H"); C=$E/cdda-cleopatra-build; T=$(readlink -f "$1"); M=$(readlink -f "$2"); mkdir -p "$3"; O=$(readlink -f "$3")
R=$E/cdda-run-fix
bash "$C/routes.sh" "$T" "$M" "$R/retail-native-cdda-1897440c59f4.kui" "$O/standard.jsonl"
kit() { # LETTER FILE ID...
  local k=$1 f=$2; shift 2
  B1_ROUTE=$([ "$k" = b1 ] && echo 1 || true) PD202_ROUTE=$([ "$k" = pd202 ] && echo 1 || true) bash "$C/routes.sh" "$T" "$M" "$f" "$O/kit-$k.jsonl" "$@"
}
D=$E/cdda-cl-batch1-port/retail-native-cdda-d-1926a68fb9b8.kui
if grep -q '&trial_y}' "$T/src/apps/games_cdda_trials.inc"; then
  kit d "$D" 1326; kit y "$E/cdda-yamazaki-build/retail-native-cdda-y-091554d03891.kui" 473
else kit d "$D" 1326 473; fi
kit f "$R/retail-native-cdda-f-43846b92db87.kui" 1395 1396
kit g "$R/retail-native-cdda-g-85afe0144d57.kui" 170
kit h "$R/retail-native-cdda-h-74331c5ed4bb.kui" 1398
I=$R/retail-native-cdda-i-e2ee7a3bd001.kui
if grep -q '&trial_sm}' "$T/src/apps/games_cdda_trials.inc"; then
  kit i "$I" 1432 1433; kit sm "$H/retail-native-cdda-sm-1b8a1fb3dd39.kui" 571 573 131 1018 1019
else kit i "$I" 131 1432 1433; fi
kit c "$R/retail-native-cdda-c-0c291a75ec0c.kui" 663
kit j "$R/retail-native-cdda-j-c8cc4d6aa6c2.kui" 032 033 220
kit l "$R/retail-native-cdda-l-398ae0c8307d.kui" 987
kit v "$R/retail-native-cdda-v-c957e13a1490.kui" 457
kit s "$R/retail-native-cdda-s-5708ddc599b8.kui" 677
kit m "$E/cdda-all-tests-19dec/retail-native-cdda-m-914a28b493c2.kui" 1230 1231 891
kit b1 "$E/cdda-b1-build/retail-native-cdda-b1-9b45e89e94cc.kui" 1147 1322 1324 1358 1359 449
if grep -q '&trial_pd202}' "$T/src/apps/games_cdda_trials.inc"; then kit pd202 "$C"/retail-native-cdda-pd202-*.kui 156; fi
