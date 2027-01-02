#!/bin/bash
# run.sh NAME DISC FRAMES [VAR=... ...]
n=$1 d=$2 f=$3; shift 3; mkdir -p /tmp/re2sim/runs; r=/tmp/re2sim/runs/$n; rm -rf $r; mkdir -p $r; cd $r; : > input.pad
[ -n "$PAD" ] && printf '%b' "$PAD" > input.pad
timeout ${LIMIT:-100} env -i "$@" PATH="$PATH" HOME="$PWD" TMPDIR="$PWD" XDG_CACHE_HOME="$PWD/cache" LD_LIBRARY_PATH=${CORE:-/tmp/re2sim/core} KUI_REAL_TICK=1 LP_NUM_THREADS=1 OMP_NUM_THREADS=1 ${CORE:-/tmp/re2sim/core}/host $d $f out ${CAP:-100} input.pad >log 2>&1; echo "exit $?" >>log
