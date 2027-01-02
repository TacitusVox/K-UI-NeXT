#!/bin/bash
# int.sh TAG ALL XF XS FRAMES : the real first intro (the trucker scene) at once: as shipped, corrected, with the sound clock
cd /tmp/re2sim; for v in s f c; do ALL=$2 LIMIT=${LIMIT:-900} CAP=${CAP:-60} ./r.sh $1$v /tmp/disc/i$v/disc.gdi $5 t10.txt KSIM_XF=$3 KSIM_XS=$4 & done; wait
python3 /tmp/table.py $1s $1f $1c; python3 cnt.py $1s $1f $1c
