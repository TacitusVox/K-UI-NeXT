#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# usage: run_all.sh OUT US_DIR EU_DIR READER.elf   (from the repository's root; sh-elf tools on the PATH)
# US_DIR and EU_DIR: 1ST_READ.BIN, IP.BIN, AUDIO64.DRV, startup-info.json. READER.elf: the reader's native-ra-aux.elf.
# The programs, their lists and the changed copies stay in OUT; keep OUT out of the repository.
set -e; here=$(cd "$(dirname "$0")" && pwd); root=$PWD; O=$1; mkdir -p $O; O=$(cd $O && pwd); US=$(cd $2 && pwd); EU=$(cd $3 && pwd); ELF=$(realpath $4); cd $O
cp $here/rd_hw.inc . ; python3 -I $here/make_emu_rd.py $root/docs/evidence/cdda-looney-tunes-l1-build/h8-rerun/model/emu.c emu_rd.c
cc -O3 -march=native -w emu_rd.c -o emu_rd -lm; sh-elf-as -little $here/stub.s -o stub.o; sh-elf-objcopy -O binary -j .text stub.o stub.bin
python3 -I $here/make_disc.py $US > us.disc; python3 -I $here/make_disc.py $EU > eu.disc
python3 -I $here/cut.py $US/1ST_READ.BIN us.cut 8c08fa10 8c015c0c 10000; python3 -I $here/cut.py $EU/1ST_READ.BIN eu.cut 8c094d68 8c015dcc 18000
run(){ # NAME us|eu PROGRAM [NAME=VALUE]: 900 million instructions, about 9 to 10 seconds of the game
    local d r; case $2 in us) d=$US; r=cbc8640,cc0f640;; eu) d=$EU; r=cbd0040,cc17040;; esac
    env ${4:-A=1} EMU_DISC=$2.disc EMU_TALOG=$1.ta EMU_RANGE=$r timeout 300 ./emu_rd $d/IP.BIN $3 900000000 8c0155e0 900000000 > $1.out 2> $1.err; }
run us-as-it-is us $US/1ST_READ.BIN EMU_TADUMP=us.list & run eu-as-it-is eu $EU/1ST_READ.BIN EMU_TADUMP=eu.list & run us-trimmed us us.cut & wait
run eu-trimmed eu eu.cut & run us-list-spoilt us $US/1ST_READ.BIN EMU_SPOIL=cbc8640,cc0f640 & run eu-list-spoilt eu $EU/1ST_READ.BIN EMU_SPOIL=cbd0040,cc17040 & wait
echo "1. Each program's own start-up, as it is, and with the drawing buffer trimmed"; for n in us-as-it-is eu-as-it-is us-trimmed eu-trimmed; do python3 -I $here/report.py $n; done
echo "2. The same, but every list that starts in the reader's memory arrives as other data"; for n in us-list-spoilt eu-list-spoilt; do python3 -I $here/report.py $n; done
echo "3. The delivered reader's own routines with the game's drawing data over their state"
for k in us eu; do for f in _kui_wire_next _kui_wire_stop _kui_wire_service; do python3 $here/over.py ./emu_rd $ELF $k.list $k $f 40; done; done
