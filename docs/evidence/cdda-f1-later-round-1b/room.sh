#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1b, check 11 (docs/cdda-f1-later-round-1b-spec.md 3.13): the room. The base reader
# 76ed0379abc9 (BASE/build/f2-base, check 1's rebuild at 31305dc9) against the new one (NEW/build/f2-new), and the
# base K-UI 31305dc93085 (BASE/build/kui-runtime.elf, BASE/runtime.kui) against the new one (GUI/build/...).
# Stop rule: the stage grows by more than 3 KiB over its base's; the worker, the gate's code or the low hook changes
# at all; K-UI grows by more than 2.5 KiB or past its first segment's gap below 8C21E000 (2,336 bytes on round 2's
# K-UI). The target of the build's reductions: at most 1.5 KiB on each side. Round 2's room.sh with these limits.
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
print('  stage end %X; room below 8CF00000 %d'%(end,0x8cf00000-end))"
  echo "native-worker.bin $(stat -c %s $b/native-worker.bin); native-ra-aux.bin $(stat -c %s $b/native-ra-aux.bin); resident-sci.bin $(stat -c %s $b/resident-sci.bin)"
  echo "reader file $(stat -c %s $b/retail-toy-test-105.kui)"
  echo "low hook observe_boot_asm.o: $(sh-elf-size -A $b/observe_boot_asm.o | awk '$1 ~ /^\.(text|data|rodata)/ {printf "%s %s  ", $1, $2}')"; }
one $B f2-base; one $N f2-new
s0=$(stat -c %s $B/build/f2-base/stage.bin); s1=$(stat -c %s $N/build/f2-new/stage.bin)
echo "stage.bin growth: $((s1-s0)) bytes ($([ $((s1-s0)) -le 3072 ] && echo 'under the 3 KiB stop' || echo 'OVER the 3 KiB stop'); $([ $((s1-s0)) -le 1536 ] && echo 'within' || echo 'over') the 1.5 KiB target)"
# The parts may carry their build label (76ed0379abc9, the new label) as text: equal with each label replaced.
python3 -I - $B/build/f2-base $N/build/f2-new <<'PY'
import sys, os
la = b'76ed0379abc9'
for part in ('native-worker.bin', 'native-ra-aux.bin', 'native-ra-aux.reloc', 'resident-sci.bin', 'resident-legacy.bin'):
    a, b = open(os.path.join(sys.argv[1], part), 'rb').read(), open(os.path.join(sys.argv[2], part), 'rb').read()
    labels = set()
    if a.count(la):
        at = a.index(la); labels.add(b[at:at + 12])
    ok = a == b or any(a.replace(la, b'L' * 12) == b.replace(l, b'L' * 12) for l in labels)
    print('%s: %d -> %d bytes; label copies %d; %s' % (part, len(a), len(b), a.count(la),
          'byte-identical (0)' if a == b else 'equal with each label replaced (0)' if ok else 'DIFFERS (stop)'))
PY
T=$(mktemp -d); trap 'rm -rf "${T:?}"' EXIT
for w in B N; do d=$([ $w = B ] && echo $B/build/f2-base || echo $N/build/f2-new)
  sh-elf-objcopy -O binary -j .text.vmu_observe_boot $d/observe_boot_asm.o $T/hook.$w; done
cmp -s $T/hook.B $T/hook.N && echo "low hook .text.vmu_observe_boot: byte-identical to the base's ($(stat -c %s $T/hook.N) bytes; 0)" \
  || echo "low hook .text.vmu_observe_boot: DIFFERS (stop)"
echo "stage symbols (sh-elf-nm -S, the base's and the new):"
for s in _kui_vmu_native_early_p2_form2_call _native_sdk_coherence_install _kui_vmu_native_resolution_cache_replay; do
  echo "  $s $(sh-elf-nm -S $B/build/f2-base/stage.elf | awk -v s=$s '$4==s {print $2}') -> $(sh-elf-nm -S $N/build/f2-new/stage.elf | awk -v s=$s '$4==s {print $2}')"; done
echo "== K-UI (spec 3.13; stop rule: K-UI grows by more than 2.5 KiB or past its first segment's gap below 8C21E000)"
kui() { echo "K-UI $2: runtime.kui $(stat -c %s $1/runtime.kui) bytes"
  sh-elf-size $1/build/kui-runtime.elf | tail -1 | awk '{print "  text "$1" data "$2" bss "$3}'
  sh-elf-readelf -lW $1/build/kui-runtime.elf | awk '$1=="LOAD" {print "  LOAD "$3" filesz "$5" memsz "$6}'; }
kui $B 31305dc93085; kui $G "$(git -C $G rev-parse --short=12 HEAD)"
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
print('under the 2.5 KiB stop rule' if g <= 2560 and t <= 2560 and free >= 0 else 'OVER the stop rule')
print('within the 1.5 KiB target' if t <= 1536 else 'over the 1.5 KiB target (code growth %d bytes)' % t)
PY
