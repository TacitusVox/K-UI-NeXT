#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# pd 1.07 round 3, check 8 (docs/cdda-early-sdk-pd107-round-3-spec.md 3.11): the room, round 2's reader
# (BASE/build/pd107-new, label 372697beaff9) against the new one (NEW/build/ramend-new). Stop rule: the stage grows
# by more than 1 KiB, or the worker by more than 512 bytes. Round 2's room.sh with this round's limits.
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
one ${1:?} pd107-new; one ${2:?} ramend-new
s0=$(stat -c %s $1/build/pd107-new/stage.bin); s1=$(stat -c %s $2/build/ramend-new/stage.bin)
w0=$(stat -c %s $1/build/pd107-new/native-worker.bin); w1=$(stat -c %s $2/build/ramend-new/native-worker.bin)
echo "stage.bin growth: $((s1-s0)) bytes ($([ $((s1-s0)) -le 1024 ] && echo 'under the 1 KiB stop' || echo 'OVER the 1 KiB stop'))"
echo "native-worker.bin growth: $((w1-w0)) bytes ($([ $((w1-w0)) -le 512 ] && echo 'under the 512-byte stop' || echo 'OVER the 512-byte stop'))"
