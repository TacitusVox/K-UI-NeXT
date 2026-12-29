#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# usage: run_fix.sh OUT US_DIR EU_DIR READER.kui BUILD_DIR   (after run_all.sh with the same OUT; BUILD_DIR: READER.kui's build)
# Both programs with the finished reader's own rows, the sound routine's among them, in the model of run_all.sh.
set -e; here=$(cd "$(dirname "$0")" && pwd); O=$(cd $1 && pwd); US=$(cd $2 && pwd); EU=$(cd $3 && pwd); K=$(realpath $4); B=$(cd $5 && pwd); cd $O
python3 $here/rows_of_reader.py $K $B $US/1ST_READ.BIN us.fixed; python3 $here/rows_of_reader.py $K $B $EU/1ST_READ.BIN eu.fixed
run(){ local d r; case $2 in us) d=$US; r=cbc8640,cc0f640;; eu) d=$EU; r=cbd0040,cc17040;; esac
    EMU_DISC=$2.disc EMU_TALOG=$1.ta EMU_RANGE=$r timeout 300 ./emu_rd $d/IP.BIN $3 900000000 8c0155e0 900000000 > $1.out 2> $1.err; }
run us-with-the-reader us us.fixed & run eu-with-the-reader eu eu.fixed & wait
for n in us-with-the-reader eu-with-the-reader; do python3 -I $here/report.py $n; done
