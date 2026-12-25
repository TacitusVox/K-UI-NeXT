#!/bin/bash
# par.sh BINARY TAG FROM SEEDS SECONDS
B=$1; TAG=$2; FROM=$3; N=$4; SEC=$5
cd /tmp/rev-data; mkdir -p rnd
for p in 0 1 2 3; do
  ( REV_SAY=1 REV_FROM=$((FROM+p*N)) REV_SEEDS=$N timeout "$SEC" "$B" > "rnd/$TAG-$p.txt" 2> "rnd/$TAG-$p.err"; echo "rc=$?" >> "rnd/$TAG-$p.txt" ) 2>/dev/null &
done
wait
for p in 0 1 2 3; do cat "rnd/$TAG-$p.txt"; tail -n 3 "rnd/$TAG-$p.err" | grep -v "^seed" ; tail -n 1 "rnd/$TAG-$p.err"; done
