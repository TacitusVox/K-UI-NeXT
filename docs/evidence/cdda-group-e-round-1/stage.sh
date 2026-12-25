#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# CD music group E round 1, the stage check (docs/cdda-group-e-round-1-spec.md 0 and 5, check 5): what the CD music
# reader S5's stage does with K-UI's records. Round 1b step 0's stage_f2b.sh, in S5's check 6 form: K-UI's records
# of the 426, written by K_TREE with the production launch check's switches (kspeed_route.sh's DEF: S2's marks and
# round 2b's restart rows; S3's store and this round's KUI_NATIVE_ENTRY_ROOT; the scan index and the GMCACHE listing
# change no answer and are not linked by route_run.sh), for S5's actual file; round 1's stage_check.c built in R_TREE
# (S5's source 713ffc33dbcf) with S5's stage switches (A1's included) as both stages; stage end 8CED84A8 (S5's);
# the start-up model's stack pointer at the heap call for the late programs and the three Re-Volt programs.
# usage: B2_CORPUS=... stage.sh K_TREE R_TREE OUTDIR NAME
set -e
H=$(cd "$(dirname "$0")" && pwd); EV=$(git -C "$H" rev-parse --show-toplevel)/docs/evidence
KT=$(readlink -f "$1"); RT=$(readlink -f "$2"); O=$(readlink -f "$3"); N=$4
M=$EV/cdda-s5-cached-route-bind/retail-native-cdda-713ffc33dbcf.kui
R2="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1"
F2="-DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1"
LR="-DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1"
KX="-DKUI_NATIVE_ZERO_TAIL_MARKS=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED=1 -DKUI_NATIVE_ZERO_TAIL_STORE=1 -DKUI_NATIVE_ENTRY_ROOT=1"
RX="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_DISC_CHECK_PASS=1"
NAMED=425:8c00f3ec,1284:8c00f3e0,1285:8c00f3e0,206:8c00f330,207:8c00f330,962:8c00f3bc,963:8c00f3bc,964:8c00f3bc
SDP=1 K_DEF="$R2 $F2 $LR $KX" R_BASE_EXTRA="$RX" R_EXTRA="$RX" NAMED=$NAMED \
  bash "$EV/cdda-f1-later-round-1b-step0/stage_f2b.sh" "$KT" "$RT" "$RT" "$M" 8CED84A8 "$O/stage-$N" \
  > "$O/stage-$N.txt" 2>&1
