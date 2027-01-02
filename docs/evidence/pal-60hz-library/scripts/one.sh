#!/bin/bash
# one.sh CONFIG GAMEDIR [OUTROOT] : make the sparse disc, run it headless, keep the trace and the covered addresses
c=$1; g=$2; o=${3:-/tmp/eu/r}/$c/$(basename $g); d=/dev/shm/d_$c_$$; mkdir -p $o $d
python3 -I /root/w/emu/mkdisc.py $g $d > $o/mk.txt 2>&1 || { echo "mkdisc $c $g: $(tail -1 $o/mk.txt)"; rm -rf $d; exit; }
case $c in N*) R=1 B=0 C=3;; P*) R=2 B=1 C=3;; V*) R=1 B=0 C=0;; J*) R=0 B=0 C=3;; W*) R=2 B=1 C=0;; esac
cd $d; KUI_TRACE=$o/t.txt KUI_COV=$d/cov.bin KUI_RAM=${RAMOUT:+$d/ram.bin} KUI_REGION=$R KUI_BROADCAST=$B KUI_CABLE=$C KUI_BREAK="$BREAKS" KUI_PAD="${PAD-9000:3 11000:8 13000:3 15000:8 17000:3 19000:8 21000:8 23000:3}" timeout $((${WALL:-60}+20)) /root/w/fc/host $d/disc.gdi ${SECS:-25} ${WALL:-60} 2>$o/err.txt
[ -s $d/cov.bin ] && gzip -1c $d/cov.bin > $o/cov.gz; [ -s $d/ram.bin ] && gzip -1c $d/ram.bin > $o/ram.gz
gzip -f $o/t.txt; rm -rf $d; echo "$c $(basename $g) $(zcat $o/t.txt.gz | grep END)"
