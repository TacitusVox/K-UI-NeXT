#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Fix S5, check 9 (docs/cdda-s5-cached-route-bind-spec.md 3.7): room. The S5 spec evidence's room.sh with this round's
# build folders: S1's reader 84b6a23bde6c (build/s5-off, the switch-off build) against the new reader (build/s5-new) in TREE:
# stage sections and end, the reader file, the other parts with the build label replaced, the front page,
# the new symbols' sizes. usage: room.sh TREE OLD_LABEL NEW_LABEL
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
cd "${1:?}" || exit 1; LO=${2:?}; LN=${3:?}
for b in s5-off s5-new; do
  echo "== $b: reader $(stat -c %s build/$b/retail-toy-test-105.kui) bytes, SHA-256 $(sha256sum build/$b/retail-toy-test-105.kui | cut -d' ' -f1)"
  echo "   stage.bin $(stat -c %s build/$b/stage.bin); front page $(sh-elf-size -A build/$b/native-ra-aux.elf | awk '$1==".front"{print $2}') of 4096"
  sh-elf-readelf -SW build/$b/stage.elf | python3 -I -c "
import sys
for l in sys.stdin:
    p=l.replace('[ ','[').split()
    if len(p)>6 and p[1] in ('.text','.rodata','.data','.bss'):
        print('   %-8s %8d at %s'%(p[1],int(p[5],16),p[3].upper()))
        if p[1]=='.bss': end=int(p[3],16)+int(p[5],16)
print('   stage end %X; room below 8CF00000: %d bytes'%(end,0x8cf00000-end))"
done
echo "stage.bin growth: $(( $(stat -c %s build/s5-new/stage.bin) - $(stat -c %s build/s5-off/stage.bin) )) bytes"
for f in native-worker.bin native-ra-aux.bin resident-sci.bin resident-legacy.bin; do python3 -I - build/s5-off/$f build/s5-new/$f $LO $LN <<'PY'
import sys
a,b=(open(p,'rb').read() for p in sys.argv[1:3]); la,lb=sys.argv[3].encode(),sys.argv[4].encode()
print('%s: %d bytes, %s'%(sys.argv[1].split('/')[-1],len(a),'byte-identical' if a==b else 'equal with the label replaced' if len(a)==len(b) and a.replace(la,b'L'*12)==b.replace(lb,b'L'*12) else 'CHANGED'))
PY
done
echo "new or changed stage functions (S5 build):"; sh-elf-nm -S build/s5-new/stage.elf | grep -E "heap_cached|route_discover_leaf|native_sdk_sci_route_bind$|native_sdk_sci_route_wait$" | sed 's/^/   /'
echo "the same in the S1 build:"; sh-elf-nm -S build/s5-off/stage.elf | grep -E "native_sdk_sci_route_bind$|native_sdk_sci_route_wait$" | sed 's/^/   /'
g=$(( $(stat -c %s build/s5-new/stage.bin) - $(stat -c %s build/s5-off/stage.bin) ))
echo "stop rule (3.7): stage growth $g bytes: $([ $g -le 768 ] && echo 'within the 768-byte stop' || echo 'OVER the 768-byte stop (stop)')"
T=$(mktemp -d); trap 'rm -rf "${T:?}"' EXIT
for w in off new; do sh-elf-objcopy -O binary -j .text.vmu_observe_boot build/s5-$w/observe_boot_asm.o $T/hook.$w; done
cmp -s $T/hook.off $T/hook.new && echo "low hook .text.vmu_observe_boot: byte-identical ($(stat -c %s $T/hook.new) bytes)" \
  || echo "low hook .text.vmu_observe_boot: DIFFERS (stop)"
