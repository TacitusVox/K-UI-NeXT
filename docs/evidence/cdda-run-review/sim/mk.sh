#!/bin/bash
# mk.sh TEST [kb1|kb0]
cd /tmp/rev-dma/sim2; K=${2:-kb1}
gcc -O2 -g -Wall -Wextra -Wno-clobbered -Wno-misleading-indentation -DSYMS="\"sym-$K.h\"" cpu.c dev.c harness.c $1.c -lm -o $1-$K
