#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# S5 spec (prototype): room. The S1 build (build/s5p-s1) against the S5 prototype (build/s5p-s5) in TREE:
# stage sections and end, the reader file, the other parts with the build label replaced, the front page,
# the new symbols' sizes. usage: room.sh TREE OLD_LABEL NEW_LABEL
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
cd "${1:?}" || exit 1; LO=${2:?}; LN=${3:?}
for b in s5p-s1 s5p-s5; do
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
echo "stage.bin growth: $(( $(stat -c %s build/s5p-s5/stage.bin) - $(stat -c %s build/s5p-s1/stage.bin) )) bytes"
for f in native-worker.bin native-ra-aux.bin resident-sci.bin resident-legacy.bin; do python3 -I - build/s5p-s1/$f build/s5p-s5/$f $LO $LN <<'PY'
import sys
a,b=(open(p,'rb').read() for p in sys.argv[1:3]); la,lb=sys.argv[3].encode(),sys.argv[4].encode()
print('%s: %d bytes, %s'%(sys.argv[1].split('/')[-1],len(a),'byte-identical' if a==b else 'equal with the label replaced' if len(a)==len(b) and a.replace(la,b'L'*12)==b.replace(lb,b'L'*12) else 'CHANGED'))
PY
done
echo "new or changed stage functions (S5 build):"; sh-elf-nm -S build/s5p-s5/stage.elf | grep -E "heap_cached|route_discover_leaf|native_sdk_sci_route_bind$|native_sdk_sci_route_wait$" | sed 's/^/   /'
echo "the same in the S1 build:"; sh-elf-nm -S build/s5p-s1/stage.elf | grep -E "native_sdk_sci_route_bind$|native_sdk_sci_route_wait$" | sed 's/^/   /'
