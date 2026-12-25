#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The launch record K-UI would make for each V-Rally program, with the two arena rows of rows.py, by
# K-UI's own functions: layout proof, the row, the exits, the record encoded and replayed, the lease.
# The tool is the Virtual-On study's (docs/evidence/cdda-odd-virtual-on), used as it is; it takes the
# rows through the test hook of the older arena table, whose checks are the ones the B1 table uses.
#
# usage: records.sh CORPUS SCRATCH > outputs/records.txt
#   CORPUS holds games/<id>/; it is read in place. SCRATCH gets the tool (under 2 MB). A few seconds.
# Addresses, sizes and answers only, never program bytes.
set -euo pipefail
C=$1; W=$2
H=$(cd "$(dirname "$0")" && pwd); T=$(cd "$H/../../.." && pwd)
mkdir -p "$W"
python3 -I "$H/rows.py" "$C" header > "$W/rows.h"
for g in 1314-T15110N-TEST-DRIVE-V-RALLY 1393-T15105D-50-V-RALLY-2-EXPERT-EDITION; do
    printf '%s\t%s\n' "$g" "$C/games/$g/1ST_READ.BIN"
done > "$W/two.tsv"
nice bash "$T/docs/evidence/cdda-odd-virtual-on/build.sh" "$T" "$W/bin" "$W/rows.h" >&2
for bits in 37ff 0; do
    echo "== exit rules $bits"
    "$W/bin/vo_records" "$bits" < "$W/two.tsv"
done
