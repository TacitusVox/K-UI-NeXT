#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 3, check 9 (docs/cdda-f1-later-round-3-spec.md 3.12 and section 0's room): the room. Round
# 1b's reader ccc4bb8af0f3 (BASE/build/f2-new, check 1's rebuild at 8eec1e9b) against the new one (NEW/build/f3-new),
# and round 1b's K-UI 8eec1e9b3db7 (BASE/build/kui-runtime.elf, BASE/runtime.kui) against the new one (GUI/build/...).
# Stop rule (3.12, measured from round 1b's reader): the stage grows by more than 5 KiB; the worker by more than 128
# bytes; the front page by more than 512 bytes or past its 4,096; the low reader at all. K-UI (section 0): its code
# grows by more than 2 KiB; runtime.kui's payload passes 4 MiB or its memory 8 MiB; the first segment may cross
# 8C21E000, and then the second segment starts at 8C220000, the three LOAD segments keep their sections and order, and
# runtime.kui grows by 8,192 bytes plus the read-only and data growth. Round 1b's room.sh with these limits.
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
  echo "front page (native-ra-aux.elf .front, of 4096) $(sh-elf-size -A $b/native-ra-aux.elf | awk '$1==".front" {print $2}')"
  echo "reader file $(stat -c %s $b/retail-toy-test-105.kui)"
  echo "low hook observe_boot_asm.o: $(sh-elf-size -A $b/observe_boot_asm.o | awk '$1 ~ /^\.(text|data|rodata)/ {printf "%s %s  ", $1, $2}')"; }
one $B f2-new; one $N f3-new
BB=$B/build/f2-new; NB=$N/build/f3-new
s0=$(stat -c %s $BB/stage.bin); s1=$(stat -c %s $NB/stage.bin)
echo "stage.bin growth: $((s1-s0)) bytes ($([ $((s1-s0)) -le 5120 ] && echo 'under the 5 KiB stop' || echo 'OVER the 5 KiB stop (stop)'))"
w0=$(stat -c %s $BB/native-worker.bin); w1=$(stat -c %s $NB/native-worker.bin)
echo "native-worker.bin growth: $((w1-w0)) bytes ($([ $((w1-w0)) -le 128 ] && echo 'under the 128-byte stop' || echo 'OVER the 128-byte stop (stop)'))"
f0=$(sh-elf-size -A $BB/native-ra-aux.elf | awk '$1==".front" {print $2}'); f1=$(sh-elf-size -A $NB/native-ra-aux.elf | awk '$1==".front" {print $2}')
echo "front page growth: $((f1-f0)) bytes, $f1 of 4096 ($([ $((f1-f0)) -le 512 ] && [ $f1 -le 4096 ] && echo 'under the stop' || echo 'OVER the stop (stop)'))"
cmp -s $BB/resident-sci.bin $NB/resident-sci.bin && echo "resident-sci.bin: byte-identical" || python3 -I - $BB $NB <<'PY'
import sys
a, b = (open(d + '/resident-sci.bin', 'rb').read() for d in sys.argv[1:3])
la, lb = b'ccc4bb8af0f3', None
for i in range(len(a) - 11):
    if a[i:i + 12] == la: lb = b[i:i + 12]; break
ok = lb is not None and a.replace(la, b'L' * 12) == b.replace(lb, b'L' * 12)
print('resident-sci.bin: %d -> %d bytes; %s' % (len(a), len(b), 'equal with the label replaced (0)' if ok else 'DIFFERS (stop)'))
PY
T=$(mktemp -d); trap 'rm -rf "${T:?}"' EXIT
for w in B N; do d=$([ $w = B ] && echo $BB || echo $NB)
  sh-elf-objcopy -O binary -j .text.vmu_observe_boot $d/observe_boot_asm.o $T/hook.$w; done
cmp -s $T/hook.B $T/hook.N && echo "low hook .text.vmu_observe_boot: byte-identical to the base's ($(stat -c %s $T/hook.N) bytes; 0)" \
  || echo "low hook .text.vmu_observe_boot: DIFFERS (stop)"
echo "stage, worker and front-page symbols (sh-elf-nm -S, the base's and the new):"
for p in stage:_kui_native_sdk_sci_family_find stage:_native_sdk_sci_route_wait stage:_native_sdk_sci_route_bind \
         stage:_kui_native_sdk_sci_late_wait native-ra-aux:_kui_wire_route_hook; do e=${p%%:*}; s=${p#*:}
  echo "  $e $s $(sh-elf-nm -S $BB/$e.elf | awk -v s=$s '$4==s {print $2}') -> $(sh-elf-nm -S $NB/$e.elf | awk -v s=$s '$4==s {print $2}')"; done
echo "== K-UI (section 0's stop rule)"
kui() { echo "K-UI $2: runtime.kui $(stat -c %s $1/runtime.kui) bytes"
  sh-elf-size $1/build/kui-runtime.elf | tail -1 | awk '{print "  text "$1" data "$2" bss "$3}'
  sh-elf-readelf -lW $1/build/kui-runtime.elf | awk '$1=="LOAD" {print "  LOAD "$3" filesz "$5" memsz "$6}'
  python3 /home/user/K-UI-NeXT/tools/runtime_package.py verify $1/runtime.kui | python3 -I -c "import json,sys;r=json.load(sys.stdin);print('  payload %d bytes, memory %d bytes, CRC32 %s'%(r['payload_bytes'],r['memory_bytes'],r['crc32']))"; }
kui $B 8eec1e9b3db7; kui $G "$(git -C $G rev-parse --short=12 HEAD)"
python3 -I - $B/build/kui-runtime.elf $G/build/kui-runtime.elf $B/runtime.kui $G/runtime.kui <<'PY'
import subprocess, sys, os
# K-UI's layout by section (the payload is a flat image of the LOAD segments by address, tools/runtime_package.py):
# .text from 8C010000; the first read-only section (.init) at the next 8 KiB step, 8C21E000 on round 1b's K-UI.
def sections(elf):
    out = subprocess.run(['sh-elf-readelf', '-SW', elf], capture_output=True, text=True).stdout
    sec = {}
    for x in out.splitlines():
        p = x.replace('[ ', '[').split()
        if len(p) > 6 and p[0].startswith('[') and p[1].startswith('.'):
            sec[p[1]] = (int(p[3], 16), int(p[5], 16), p[2])
    return sec
def loads(elf):
    out = subprocess.run(['sh-elf-readelf', '-lW', elf], capture_output=True, text=True).stdout
    l = [x.split() for x in out.splitlines() if x.split()[:1] == ['LOAD']]
    m = out.split('Section to Segment mapping:')[1].splitlines()
    return [(int(x[2], 16), int(x[4], 16), int(x[5], 16)) for x in l], [' '.join(x.split()[1:]) for x in m if x.strip()[:2].isdigit()][:len(l)]
a, b = sections(sys.argv[1]), sections(sys.argv[2])
g = os.path.getsize(sys.argv[4]) - os.path.getsize(sys.argv[3])
loaded = lambda s: {k: v for k, v in s.items() if v[2] == 'PROGBITS' and v[0] >= 0x8c010000}
la, lb = loaded(a), loaded(b)
text_growth = lb['.text'][1] - la['.text'][1]
other = sum(v[1] for k, v in lb.items() if k != '.text') - sum(v[1] for k, v in la.items() if k != '.text')
text_end = lb['.text'][0] + lb['.text'][1]
print('code (.text) growth: %d bytes (%s the 2 KiB stop)' % (text_growth, 'under' if text_growth <= 2048 else 'OVER'))
print('read-only and data growth (loaded sections other than .text): %d bytes' % other)
print('runtime.kui growth: %d bytes' % g)
print('.text: 8C010000 to %08X; .init at %08X (base %08X); %s' % (text_end, lb['.init'][0], la['.init'][0],
      'the code does not cross 8C21E000' if text_end <= 0x8c21e000 and lb['.init'][0] == 0x8c21e000 else 'CROSSED 8C21E000'))
moved = sorted(k for k in la if k in lb and k != '.text' and lb[k][0] - la[k][0] != 0)
print('sections that moved: %s' % (', '.join('%s %08X -> %08X' % (k, la[k][0], lb[k][0]) for k in moved) or 'none'))
for name, elf in (('base', sys.argv[1]), ('new', sys.argv[2])):
    seg, m = loads(elf)
    print('%s LOAD segments: %s' % (name, '; '.join('%08X filesz %X memsz %X [%s]' % (s[0], s[1], s[2], mm) for s, mm in zip(seg, m))))
if text_end <= 0x8c21e000:
    print('room left for code below 8C21E000: %d bytes' % (0x8c21e000 - text_end))
    # The code grew into the zero gap below .init, so the file grows by the read-only and data growth alone.
    print('runtime.kui growth %d = the read-only/data growth %d (the code grew into the gap below 8C21E000): %s'
          % (g, other, 'equal' if g == other else 'DIFFERS'))
    print('LOAD grouping: %s' % ('unchanged' if len(loads(sys.argv[1])[0]) == len(loads(sys.argv[2])[0]) else
          'the linker joined .text and the read-only segment into one LOAD (the gap below .init is now under the '
          '0x80 segment alignment); .text, .init, .fini and .rodata keep their addresses; .eh_frame and the data '
          'sections follow the .rodata growth; the package is a flat image by address'))
else:
    second = lb['.init'][0]
    expect = 8192 + text_growth + other
    print('.init at %08X (%s); runtime.kui growth %d against 8,192 + growth = %d: %s' % (second,
          'the one 8 KiB step' if second == 0x8c220000 else 'NOT 8C220000 (stop)', g, expect, 'equal' if g == expect else 'DIFFERS'))
PY
for f in $B/runtime.kui $G/runtime.kui; do python3 /home/user/K-UI-NeXT/tools/runtime_package.py verify $f | python3 -I -c "
import json,sys;r=json.load(sys.stdin)
print('%s: payload %d of 4,194,304 (%d left); memory %d of 8,388,608 (%d left)'%(sys.argv[1],r['payload_bytes'],4194304-r['payload_bytes'],r['memory_bytes'],8388608-r['memory_bytes']))" $(basename $(dirname $f)); done
