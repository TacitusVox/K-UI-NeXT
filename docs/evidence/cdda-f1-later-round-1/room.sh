#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1, check 9 (docs/cdda-f1-later-round-1-spec.md 3.11): the room. The base reader
# 36dda6dc085a (BASE/build/ramend-new, check 1's rebuild at fb41effd) against the new one (NEW/build/zt-new), and
# the base K-UI fb41effd8238 (BASE/build/kui-runtime.elf, BASE/runtime.kui) against the new one (GUI/build/...).
# Stop rule: the stage grows by more than 1 KiB; the worker or the low hook (observe_boot_asm.o, from
# vmu_maple_observe_boot.S) changes at all; K-UI grows by more than 4 KiB or past its first segment's gap below
# 8C21E000. pd 1.07 round 3's room.sh with this round's limits and K-UI's part.
# usage: room.sh BASE NEW GUI
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
B=$(readlink -f ${1:?}); N=$(readlink -f ${2:?}); G=$(readlink -f ${3:?})
one() { cd $1 || exit 1; b=build/$2; echo "== $2 (in $(basename $1))"; echo "stage.bin $(stat -c %s $b/stage.bin)"
  sh-elf-readelf -SW $b/stage.elf | python3 -I -c "
import sys
for l in sys.stdin:
    p=l.replace('[ ','[').split()
    if len(p)>6 and p[1] in ('.text','.rodata','.bss'):
        print('  %-8s %8d at %s'%(p[1],int(p[5],16),p[3].upper()))
        if p[1]=='.bss': end=int(p[3],16)+int(p[5],16)
print('  stage end %X'%end)"
  echo "native-worker.bin $(stat -c %s $b/native-worker.bin)"
  python3 /home/user/K-UI-NeXT/docs/evidence/cdda-room-round-2/share_layout.py $b | tail -2
  echo "low hook observe_boot_asm.o: $(sh-elf-size -A $b/observe_boot_asm.o | awk '$1 ~ /^\.(text|data|rodata)/ {printf "%s %s  ", $1, $2}')"; }
one $B ramend-new; one $N zt-new
s0=$(stat -c %s $B/build/ramend-new/stage.bin); s1=$(stat -c %s $N/build/zt-new/stage.bin)
echo "stage.bin growth: $((s1-s0)) bytes ($([ $((s1-s0)) -le 1024 ] && echo 'under the 1 KiB stop' || echo 'OVER the 1 KiB stop'))"
# The worker carries its build label (36dda6dc085a, 005d600b1889) as text: equal with each label replaced.
python3 -I - $B/build/ramend-new/native-worker.bin $N/build/zt-new/native-worker.bin <<'PY'
import sys
a, b = open(sys.argv[1], 'rb').read(), open(sys.argv[2], 'rb').read()
la, lb = b'36dda6dc085a', b'005d600b1889'
print('native-worker.bin growth: %d bytes; bytes differing: %d; label copies %d and %d; with each label replaced: %s'
      % (len(b) - len(a), sum(x != y for x, y in zip(a, b)), a.count(la), b.count(lb),
         'byte-identical (0)' if a.replace(la, b'L' * 12) == b.replace(lb, b'L' * 12) else 'DIFFERS (stop)'))
PY
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
for w in B N; do d=$([ $w = B ] && echo $B/build/ramend-new || echo $N/build/zt-new)
  sh-elf-objcopy -O binary -j .text.vmu_observe_boot $d/observe_boot_asm.o $T/hook.$w; done
cmp -s $T/hook.B $T/hook.N && echo "low hook .text.vmu_observe_boot: byte-identical to the base's ($(stat -c %s $T/hook.N) bytes; 0)" \
  || echo "low hook .text.vmu_observe_boot: DIFFERS (stop)"
echo "== K-UI (spec 3.11; stop rule: K-UI grows by more than 4 KiB or past its first segment's gap below 8C21E000)"
kui() { echo "K-UI $2: runtime.kui $(stat -c %s $1/runtime.kui) bytes"
  sh-elf-size $1/build/kui-runtime.elf | tail -1 | awk '{print "  text "$1" data "$2" bss "$3}'
  sh-elf-readelf -lW $1/build/kui-runtime.elf | awk '$1=="LOAD" {print "  LOAD "$3" filesz "$5" memsz "$6}'; }
kui $B fb41effd8238; kui $G "$(git -C $G rev-parse --short=12 HEAD)"
python3 -I - $B/build/kui-runtime.elf $G/build/kui-runtime.elf $B/runtime.kui $G/runtime.kui <<'PY'
import subprocess, sys, os
def first(elf):
    out = subprocess.run(['sh-elf-readelf', '-lW', elf], capture_output=True, text=True).stdout
    loads = [l.split() for l in out.splitlines() if l.split()[:1] == ['LOAD']]
    return int(loads[0][2], 16), int(loads[0][5], 16)
def text(elf):
    return int(subprocess.run(['sh-elf-size', elf], capture_output=True, text=True).stdout.splitlines()[-1].split()[0])
(a0, m0), (a1, m1) = first(sys.argv[1]), first(sys.argv[2])
g = os.path.getsize(sys.argv[4]) - os.path.getsize(sys.argv[3]); t = text(sys.argv[2]) - text(sys.argv[1])
free = 0x8c21e000 - (a1 + m1)
print('runtime.kui growth: %d bytes; code (text) growth: %d bytes; the first segment grew 0x%x, 0x%x (%d) bytes still free below 8C21E000'
      % (g, t, m1 - m0, free, free))
print('under the 4 KiB stop rule' if g <= 4096 and t <= 4096 and free >= 0 else 'OVER the stop rule')
PY
