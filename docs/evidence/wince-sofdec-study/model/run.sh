#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# run.sh NAME PROGRAM FRAMES [KSIM_...=... ...] [-- plan.py extras]   one emulator run, in $RUNS/NAME
# PROGRAM: stock, intro, s2, s3, s4 (Championship Surfer, untouched or with that build's edits), tomb, armada (untouched)
# CORE: link.py's directory with the host in it. KIT: the unpacked Surfer 4 source kit. RUNS: a private directory.
# SURF, TOMB, ARMADA: the CHDs. 60 frames are a second. Everything a run writes stays private: ksim.csv and the log.
set -euo pipefail; umask 077; ulimit -c 0
: "${CORE:?}" "${RUNS:?}"
H=$(dirname "$(realpath "$0")") name=$1 program=$2 frames=$3; shift 3
vars=(); while [ $# -gt 0 ] && [ "$1" != -- ]; do vars+=("$1"); shift; done; [ $# -gt 0 ] && shift
d=$RUNS/$name; rm -rf "$d"; mkdir -p "$d"; cd "$d"; : >input.pad; echo "${vars[*]-}" >env.txt
case $program in
  tomb|armada)
    disc=${program^^}; disc=${!disc:?}; cp "$H/games/$program.txt" game.txt; vars+=(KSIM_GAME="$PWD/game.txt");;
  *)
    : "${KIT:?}"; disc=${SURF:?}
    export PYTHONPATH=$KIT/qvu1 PYTHONDONTWRITEBYTECODE=1
    vars+=(RAM_KD="$(python3 -B "$KIT/live/media.py" surf "$disc")" QVU_APPLY=1)
    python3 -B "$H/plan.py" "$disc" "$KIT" "$program" "$@" >plan.txt;;
esac
env -i KSIM=1 "${vars[@]}" PATH="$PATH" HOME="$PWD" TMPDIR="$PWD" XDG_CACHE_HOME="$PWD/cache" LD_LIBRARY_PATH="$CORE" \
  KUI_REAL_TICK=1 LP_NUM_THREADS=1 OMP_NUM_THREADS=1 "$CORE/host" "$disc" "$frames" out 100000 input.pad >log 2>&1 || echo "exit $?" >>log
