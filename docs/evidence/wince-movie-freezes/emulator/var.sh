#!/bin/bash
# var.sh OUT A B C patch... : a disc with the title logo = A, first intro = B, second = C, and patches of the program
o=$1 a=$2 b=$3 c=$4; shift 4
P=(); for x in "$@"; do case $x in alias=*) P+=("$x");; *) P+=("patch=$x");; esac; done
cd /tmp/re2sim && rm -rf $o && python3 build.py $o /tmp/g/x/re2a ZMOVIE/TITLELE.SFD=mov/$a.SFD ZMOVIE/OPN1STL.SFD=mov/$b.SFD ZMOVIE/OPN2NDL.SFD=mov/$c.SFD patch=0xbbaa2:40e0 patch=0xbbbf0:40e0 patch=0xf452:78eb patch=0xf4b4:78e1 "${P[@]}" | grep -v '^ZM' | tail -12
