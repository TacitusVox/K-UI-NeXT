#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Early SDK pd 1.07 round 2 (docs/cdda-early-sdk-pd107-spec.md 3.11, check 11): the room, the CART fix's reader
# (BASE/build/cart-new, label 8f3c7caca525) against the new one (NEW/build/pd107-new). Stop rule: the worker grows by
# more than 1 KiB, or the stage by more than 4 KiB. From the CART round's room.sh.
# usage: room.sh BASE NEW
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
one() { cd $1 || exit 1; b=build/$2; echo "== $b (in $(basename $1))"; echo "stage.bin $(stat -c %s $b/stage.bin)"
  sh-elf-readelf -SW $b/stage.elf | python3 -I -c "
import sys
for l in sys.stdin:
    p=l.replace('[ ','[').split()
    if len(p)>6 and p[1] in ('.text','.rodata','.bss'):
        print('  %-8s %8d at %s'%(p[1],int(p[5],16),p[3].upper()))
        if p[1]=='.bss': end=int(p[3],16)+int(p[5],16)
print('  stage end %X'%end)"
  echo "native-worker.bin $(stat -c %s $b/native-worker.bin)"
  python3 /home/user/K-UI-NeXT/docs/evidence/cdda-room-round-2/share_layout.py $b | tail -2; }
one ${1:?} cart-new; one ${2:?} pd107-new
s0=$(stat -c %s $1/build/cart-new/stage.bin); s1=$(stat -c %s $2/build/pd107-new/stage.bin)
w0=$(stat -c %s $1/build/cart-new/native-worker.bin); w1=$(stat -c %s $2/build/pd107-new/native-worker.bin)
echo "stage.bin growth: $((s1-s0)) bytes ($([ $((s1-s0)) -le 4096 ] && echo 'under the 4 KiB stop' || echo 'OVER the 4 KiB stop'))"
echo "native-worker.bin growth: $((w1-w0)) bytes ($([ $((w1-w0)) -le 1024 ] && echo 'under the 1 KiB stop' || echo 'OVER the 1 KiB stop'))"
