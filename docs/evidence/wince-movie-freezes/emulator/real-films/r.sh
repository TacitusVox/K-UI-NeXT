#!/bin/bash
# r.sh NAME GDI FRAMES TRACE [VAR=...] : as k.sh, on a disc of its own path
n=$1 d=$2 f=$3 t=$4; shift 4
cd /tmp/re2sim; LIMIT=${LIMIT:-50} ./run.sh $n $d $f KSIM=1 KSIM_ALL=${ALL:-1.6} KSIM_PS=0.15 KSIM_YF=1 KSIM_YS=1 KSIM_XF=30 KSIM_SEED=${SEED:-1} KSIM_WIN=2 KSIM_ADAPT=3 KSIM_GAME=/tmp/re2sim/model/games/${GAME:-re2}.txt RTRACE=/tmp/re2sim/$t RKD=${KD:-8c139800} "$@"
