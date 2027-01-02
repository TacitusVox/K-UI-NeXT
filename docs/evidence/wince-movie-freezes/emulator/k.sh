#!/bin/bash
# k.sh NAME DISC FRAMES TRACE [VAR=...] : a run with the card model on
n=$1 d=$2 f=$3 t=$4; shift 4
cd /tmp/re2sim; LIMIT=${LIMIT:-50} ./run.sh $n /tmp/re2sim/$d/disc.gdi $f KSIM=1 KSIM_ALL=${ALL:-1.6} KSIM_PS=0.15 KSIM_YF=1 KSIM_YS=1 KSIM_XF=30 KSIM_SEED=${SEED:-1} KSIM_WIN=2 KSIM_ADAPT=3 KSIM_GAME=/tmp/re2sim/model/games/${GAME:-re2}.txt RTRACE=/tmp/re2sim/$t RKD=8c139800 "$@"
