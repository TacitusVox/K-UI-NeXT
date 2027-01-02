#!/bin/bash
# ks.sh NAME DISC FRAMES [VAR=...] : KISS from power-on through GAME, NEW GAME, SLEEPLESS into the first level
n=$1 d=$2 f=$3; shift 3
PAD='300 308 3\n450 458 3\n600 608 3\n750 758 3\n900 908 0\n1020 1028 0\n1140 1148 0\n'"$MORE" LIMIT=${LIMIT:-115} CAP=${CAP:-1} /tmp/re2sim/run2.sh $n /tmp/disc/$d/disc.gdi $f CAPFROM=999999 "$@" KEEP_RAM=1
cd /tmp/re2sim; python3 thin.py $n ${KEEP:-60}
awk -F, 'NR>1{if(m==""||$12<m){m=$12;f=$1}} END{printf "fewest free pages %s at frame %s; ",m,f}' runs/$n/telemetry.csv; awk -F, 'NR>1&&$1%400==0{printf "%s:%s ",$1,$12} END{print ""}' runs/$n/telemetry.csv
awk -F, 'NR>1 && $2!=p {print $1; p=$2}' runs/$n/telemetry.csv | tail -1 | sed "s/^/$n last new picture at frame /"; tail -n1 runs/$n/log
