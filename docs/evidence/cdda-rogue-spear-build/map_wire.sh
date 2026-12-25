#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Check 10 (docs/cdda-rogue-spear-study.md 6.5): ../cdda-yamazaki-build/map_wire.sh for reader r, with 212 slots (what the
# owner's copy takes), 224 and 225. The disc is that script's authored one of 99 tracks, so 212 slots are 99 and 113 here.
# usage: map_wire.sh KUI_MAKELOG R_MAKELOG STANDARD_MAKELOG READER_R.kui
set -e
H=$(cd "$(dirname "$0")" && pwd)
bash <(sed -e "s|^H=.*; T=\$(git.*W=|H='$H/../cdda-yamazaki-build'; T=\$(git -C \"\$H\" rev-parse --show-toplevel); W=|" \
  -e 's/^for x in 8 26 27; do/for x in 14 26 27; do/' "$H/../cdda-yamazaki-build/map_wire.sh") "$@"
