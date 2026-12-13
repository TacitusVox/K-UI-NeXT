#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Early SDK CART fix (docs/cdda-early-sdk-cart-spec.md 3.3, check 7): the room, round 1's reader (BASE/build/esdk-new,
# label 2e92c839c1aa) against the new one (NEW/build/cart-new). Stop rule: stage growth over 1 KiB.
# Stage end = the stage's .bss start + size; worker free = docs/evidence/cdda-room-round-2/share_layout.py's room.
# The worker is compared byte by byte with each build's own label masked (the label is compiled in).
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
one ${1:?} esdk-new; one ${2:?} cart-new
s0=$(stat -c %s $1/build/esdk-new/stage.bin); s1=$(stat -c %s $2/build/cart-new/stage.bin)
w0=$(stat -c %s $1/build/esdk-new/native-worker.bin); w1=$(stat -c %s $2/build/cart-new/native-worker.bin)
echo "stage.bin growth: $((s1-s0)) bytes ($([ $((s1-s0)) -le 1024 ] && echo 'under the 1 KiB stop' || echo 'OVER the 1 KiB stop'))"
echo "native-worker.bin growth: $((w1-w0)) bytes"
python3 -I -c "
import sys
a=open(sys.argv[1],'rb').read().replace(b'2e92c839c1aa',b'LABEL_______');b=open(sys.argv[2],'rb').read().replace(b'8f3c7caca525',b'LABEL_______')
print('native-worker.bin with the label masked: %s'%('identical' if a==b else 'DIFFERS'))" $1/build/esdk-new/native-worker.bin $2/build/cart-new/native-worker.bin
