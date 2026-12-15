#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# S4 spec step 0 (docs/cdda-s4-family-reuse-spec.md 3.6): the room of the prototype. OFF and ON are folders holding
# one build's outputs (retail-toy-test-105.kui, stage.elf, stage.bin, native-worker.bin, native-ra-aux.bin,
# native-ra-aux.elf, resident-sci.bin, observe_boot_asm.o): the recipe of fix A1 without and with
# TOY_LATE_FAMILY_REUSE=1, built in the prototype tree. Labels: OFF 75805fbde542, ON 000000005400 (a prototype label).
# usage: room.sh OFF ON
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
A=$(readlink -f ${1:?}); B=$(readlink -f ${2:?})
one() { echo "== $(basename $1)"; echo "reader file $(stat -c %s $1/retail-toy-test-105.kui) SHA-256 $(sha256sum < $1/retail-toy-test-105.kui | cut -c1-64)"
  echo "stage.bin $(stat -c %s $1/stage.bin)"
  sh-elf-readelf -SW $1/stage.elf | python3 -I -c "
import sys
for l in sys.stdin:
    p=l.replace('[ ','[').split()
    if len(p)>6 and p[1] in ('.text','.rodata','.bss'):
        print('  %-8s %8d at %s'%(p[1],int(p[5],16),p[3].upper()))
        if p[1]=='.bss': end=int(p[3],16)+int(p[5],16)
print('  stage end %X; room below 8CF00000 %d'%(end,0x8cf00000-end))"
  echo "native-worker.bin $(stat -c %s $1/native-worker.bin); native-ra-aux.bin $(stat -c %s $1/native-ra-aux.bin); resident-sci.bin $(stat -c %s $1/resident-sci.bin)"
  echo "front page (native-ra-aux.elf .front, of 4096) $(sh-elf-size -A $1/native-ra-aux.elf | awk '$1==".front" {print $2}')"
  echo "low hook observe_boot_asm.o: $(sh-elf-size -A $1/observe_boot_asm.o | awk '$1 ~ /^\.(text|data|rodata)/ {printf "%s %s  ", $1, $2}')"; }
one $A; one $B
lab() { python3 -I - "$1" "$2" "$3" <<'PY'
import sys
a=open(sys.argv[1],'rb').read(); b=open(sys.argv[2],'rb').read()
n=a.count(b'75805fbde542'); a=a.replace(b'75805fbde542',b'000000005400')
print('%s: %s (label replaced in %d places)'%(sys.argv[3],'byte-identical' if a==b else 'DIFFERENT',n))
PY
}
for f in native-worker.bin native-ra-aux.bin resident-sci.bin; do lab $A/$f $B/$f $f; done
cmp -s $A/observe_boot_asm.o $B/observe_boot_asm.o && echo "low hook object: byte-identical" || echo "low hook object: DIFFERENT"
s0=$(stat -c %s $A/stage.bin); s1=$(stat -c %s $B/stage.bin)
echo "stage.bin growth: $((s1-s0)) bytes ($([ $((s1-s0)) -le 384 ] && echo 'within the 384-byte stop' || echo 'OVER the 384-byte stop (stop)'))"
echo "the changed functions (sh-elf-nm -S, OFF then ON, sizes in hex; names that occur once in each):"
uniq1() { sh-elf-nm -S $1 | awk 'NF==4 {print $4, $2}' | sort | awk '{n[$1]++; s[$1]=$2} END {for (k in n) if (n[k]==1) print k, s[k]}' | sort; }
join -a1 -a2 -e - -o 0,1.2,2.2 <(uniq1 $A/stage.elf) <(uniq1 $B/stage.elf) | awk '$2!=$3 {print "  "$1, $2, "->", $3}'
