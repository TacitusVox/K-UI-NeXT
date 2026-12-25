#!/bin/bash
# mksym.sh KNAME : symbols of the three programs
B=/tmp/rev-dma/$1; NM=/tmp/rev-dma/src/.deps/sh-elf/bin/sh-elf-nm; O=/tmp/rev-dma/sim2/sym-$1.h; : > $O
for x in "R resident-sci.elf" "A native-ra-aux.elf" "W native-worker.elf"; do set -- $x; $NM $B/$2 | awk -v P=$1 '$2 ~ /^[A-Za-z]$/ {n=$3; sub(/^_/,"",n); if(n ~ /^[A-Za-z_][A-Za-z0-9_]*$/ && !(n in s)) {s[n]=1; printf "#define %s_%s 0x%su\n",P,n,$1}}' >> $O; done
