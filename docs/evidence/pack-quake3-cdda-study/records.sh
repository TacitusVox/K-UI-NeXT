#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The launch record K-UI would make for Quake III's game program with the fixed place of rows.py, by
# K-UI's own functions: layout proof, the row, the exits, the record encoded and replayed, the lease.
# The tool is the Virtual-On study's (docs/evidence/cdda-odd-virtual-on); it takes the row through the
# test hook of the older table of fixed places, whose checks are the ones round B1's table uses. Its
# build script is older than the pd 2.02 source file, so a scratch copy gets that file's name added.
#
# usage: records.sh FILES SCRATCH > outputs/records.txt
#   FILES is the owner's unpacked folder, read in place. SCRATCH gets the tool (under 2 MB).
# Addresses, sizes and answers only, never program bytes.
set -euo pipefail
F=$1; W=$2
H=$(cd "$(dirname "$0")" && pwd); T=$(cd "$H/../../.." && pwd)
mkdir -p "$W/tool"
python3 -I "$H/rows.py" "$F" header > "$W/rows.h"
printf 'QUAKE3/Q3_USA.BIN\t%s\n' "$F/QUAKE3/Q3_USA.BIN" > "$W/one.tsv"
cp "$T/docs/evidence/cdda-odd-virtual-on/build.sh" "$T/docs/evidence/cdda-odd-virtual-on/vo_records.c" "$W/tool/"
sed -i 's/vmu_native_discovery_pd107 hash/vmu_native_discovery_pd107 vmu_native_discovery_pd202 hash/' "$W/tool/build.sh"
grep -q vmu_native_discovery_pd202 "$W/tool/build.sh"
nice bash "$W/tool/build.sh" "$T" "$W/bin" "$W/rows.h" >&2
for bits in 37ff 0; do
    echo "== exit rules $bits"
    "$W/bin/vo_records" "$bits" < "$W/one.tsv" || echo "  (the tool ends with an error where no record is made)"
done
