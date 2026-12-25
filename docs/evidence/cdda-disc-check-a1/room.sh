#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Fix A1, check 7 (docs/cdda-disc-check-a1-spec.md 3.8): the room. Round 3's reader 40a75f064390 (BASE/build/f3-new,
# step 0's rebuild, 9d66064f...316a) against the new one (NEW/build/a1-new). Stop rule (3.8): the stage grows by more
# than 128 bytes, the worker by more than 64, or the auxiliary, the front page, the low reader or the low hook change
# at all (label replaced). Round 3's room.sh with these limits; no K-UI (none is built).
# usage: room.sh BASE NEW
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
B=$(readlink -f ${1:?}); N=$(readlink -f ${2:?})
one() { cd $1 || exit 1; b=build/$2; echo "== $2 (in $(basename $1))"; echo "stage.bin $(stat -c %s $b/stage.bin)"
  sh-elf-readelf -SW $b/stage.elf | python3 -I -c "
import sys
for l in sys.stdin:
    p=l.replace('[ ','[').split()
    if len(p)>6 and p[1] in ('.text','.rodata','.bss'):
        print('  %-8s %8d at %s'%(p[1],int(p[5],16),p[3].upper()))
        if p[1]=='.bss': end=int(p[3],16)+int(p[5],16)
print('  stage end %X; room below 8CF00000 %d'%(end,0x8cf00000-end))"
  echo "native-worker.bin $(stat -c %s $b/native-worker.bin); native-ra-aux.bin $(stat -c %s $b/native-ra-aux.bin); resident-sci.bin $(stat -c %s $b/resident-sci.bin)"
  echo "front page (native-ra-aux.elf .front, of 4096) $(sh-elf-size -A $b/native-ra-aux.elf | awk '$1==".front" {print $2}')"
  echo "reader file $(stat -c %s $b/retail-toy-test-105.kui)"
  echo "low hook observe_boot_asm.o: $(sh-elf-size -A $b/observe_boot_asm.o | awk '$1 ~ /^\.(text|data|rodata)/ {printf "%s %s  ", $1, $2}')"; }
one $B f3-new; one $N a1-new
BB=$B/build/f3-new; NB=$N/build/a1-new
LB=$(python3 /home/user/K-UI-NeXT/tools/runtime_package.py verify $BB/retail-toy-test-105.kui | python3 -I -c "import json,sys;print(json.load(sys.stdin)['build'])")
LN=$(python3 /home/user/K-UI-NeXT/tools/runtime_package.py verify $NB/retail-toy-test-105.kui | python3 -I -c "import json,sys;print(json.load(sys.stdin)['build'])")
echo "labels: base $LB, new $LN"
s0=$(stat -c %s $BB/stage.bin); s1=$(stat -c %s $NB/stage.bin)
echo "stage.bin growth: $((s1-s0)) bytes ($([ $((s1-s0)) -le 128 ] && echo 'within the 128-byte stop' || echo 'OVER the 128-byte stop (stop)'))"
w0=$(stat -c %s $BB/native-worker.bin); w1=$(stat -c %s $NB/native-worker.bin)
echo "native-worker.bin growth: $((w1-w0)) bytes ($([ $((w1-w0)) -le 64 ] && echo 'within the 64-byte stop' || echo 'OVER the 64-byte stop (stop)'))"
f0=$(sh-elf-size -A $BB/native-ra-aux.elf | awk '$1==".front" {print $2}'); f1=$(sh-elf-size -A $NB/native-ra-aux.elf | awk '$1==".front" {print $2}')
echo "front page: $f0 -> $f1 bytes of 4096 ($([ $f0 = $f1 ] && echo 'unchanged' || echo 'CHANGED (stop)'))"
for f in native-ra-aux.bin resident-sci.bin; do python3 -I - $BB/$f $NB/$f $LB $LN <<'PY'
import sys, os
a, b = (open(p, 'rb').read() for p in sys.argv[1:3])
la, lb = sys.argv[3].encode(), sys.argv[4].encode()
name = os.path.basename(sys.argv[1])
if a == b:
    print('%s: %d bytes, byte-identical' % (name, len(a)))
else:
    ok = len(a) == len(b) and a.replace(la, b'L' * 12) == b.replace(lb, b'L' * 12)
    print('%s: %d -> %d bytes; %s' % (name, len(a), len(b), 'equal with the label replaced (%d places)' % a.count(la) if ok else 'DIFFERS (stop)'))
PY
done
T=$(mktemp -d); trap 'rm -rf "${T:?}"' EXIT
for w in B N; do d=$([ $w = B ] && echo $BB || echo $NB)
  sh-elf-objcopy -O binary -j .text.vmu_observe_boot $d/observe_boot_asm.o $T/hook.$w; done
cmp -s $T/hook.B $T/hook.N && echo "low hook .text.vmu_observe_boot: byte-identical to the base's ($(stat -c %s $T/hook.N) bytes)" \
  || echo "low hook .text.vmu_observe_boot: DIFFERS (stop)"
echo "the changed functions (sh-elf-nm -S, the base's and the new):"
for p in stage:_native_passive_run native-worker:_kui_vmu_native_passive_arm; do e=${p%%:*}; s=${p#*:}
  echo "  $e $s $(sh-elf-nm -S $BB/$e.elf | awk -v s=$s '$4==s {print $2}') -> $(sh-elf-nm -S $NB/$e.elf | awk -v s=$s '$4==s {print $2}')"; done
r0=$(stat -c %s $BB/retail-toy-test-105.kui); r1=$(stat -c %s $NB/retail-toy-test-105.kui)
echo "reader file: $r0 -> $r1 bytes ($((r1-r0)))"
