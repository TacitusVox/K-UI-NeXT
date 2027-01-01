#!/bin/bash
# run2.sh NAME DISC FRAMES [VAR=...] : as run.sh with the host that saves and loads states (SAVE_AT, SAVE_TO, LOAD, LOADED_FRAME, CAPFROM, CAPTO, RAM_AT)
n=$1 d=$2 f=$3; shift 3; r=/tmp/re2sim/runs/$n; rm -rf $r; mkdir -p $r; cd $r; printf '%b' "$PAD" > input.pad
timeout ${LIMIT:-100} env -i "$@" PATH="$PATH" HOME="$PWD" TMPDIR="$PWD" XDG_CACHE_HOME="$PWD/cache" LD_LIBRARY_PATH=/tmp/re2sim/core KUI_REAL_TICK=1 LP_NUM_THREADS=1 OMP_NUM_THREADS=1 /tmp/re2sim/core/host2 $d $f out ${CAP:-100} input.pad >log 2>&1; echo "exit $?" >>log
