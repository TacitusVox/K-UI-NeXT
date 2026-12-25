#!/bin/bash
# runm.sh MODE FIRST SEEDS READS
cd /tmp/rev-dma/sim2
for K in kb1 kb0; do ./t_fuzz-$K /tmp/rev-dma/$K $2 $3 $4 "$1" > out-$K-$1.txt 2>&1 & done; wait
for K in kb1 kb0; do echo "== $K $(tail -4 out-$K-$1.txt | cut -c1-900)"; done
