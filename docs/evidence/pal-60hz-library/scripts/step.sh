# step.sh CFG NNN TAG "BREAKS" ADDR:OLD:NEW ... : one test run with breaks; prints picture line, the breaks in order, last disc reads and PC samples
cfg=$1;n=$2;tag=$3;br=$4;shift 4
cd /tmp/eu
KUI_BREAK="$br" python3 try.py $cfg $n $tag "$@" -s ${SECS:-25} ${PADS:+-p "$PADS"} | tail -1
z=$(ls t/$tag/$cfg/$n-*/t.txt.gz)
zcat $z | grep " AT " | cut -c1-${W:-50} | head -${H:-40}
zcat $z | grep DISC | tail -1
zcat $z | grep " PC " | tail -2
