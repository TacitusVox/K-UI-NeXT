cd ~/w/emu; mkdir -p disc/sw; ls ~/w/pal | while read g; do [ -f ~/w/pal/$g/0WINCEOS.BIN ] && echo $g; done > ce.txt
one(){ g=$1; d=disc/sw/$g; python3 mkdisc.py ~/w/pal/$g $d > $d.log 2>&1 || { echo "$g mkdisc failed"; return; }
 STEP=12 timeout 90 ./go.sh sw_n_$g ~/w/emu/$d/disc.gdi 48 3 0 1 >/dev/null 2>&1; STEP=12 timeout 90 ./go.sh sw_p_$g ~/w/emu/$d/disc.gdi 48 3 1 2 >/dev/null 2>&1; rm -rf $d; echo "$g done"; }
export -f one; mkdir -p disc/sw; xargs -P 4 -I{} bash -c 'one {}' < ce.txt > sweep.txt 2>&1; echo ALL >> sweep.txt
