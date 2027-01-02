#!/bin/bash
# cal.sh TAG XF XS FRAMES : the three programs on one setting of the card's losses
cd /tmp/re2sim; for v in s f c; do d=re2; [ $v = f ] && d=re2f; [ $v = c ] && d=re2c
LIMIT=${LIMIT:-170} ./r.sh $1$v /tmp/disc/$d/disc.gdi $4 t10.txt KSIM_XF=$2 KSIM_XS=$3 & done; wait; python3 /tmp/table.py $1s $1f $1c; python3 cnt.py $1s $1f $1c
