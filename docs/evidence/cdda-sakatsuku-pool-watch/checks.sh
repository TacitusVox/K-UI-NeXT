#!/bin/bash
# Checks 2-4 of docs/cdda-sakatsuku-pool-watch.md on the pool-watch reader. usage: checks.sh ID
S=/tmp/claude-0/-home-user-K-UI-NeXT/ab916df9-0d73-5544-8f98-7ed71687a0dd/scratchpad; ID=$1
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
B=$S/pw/wt/build/pw-$ID; B1=/home/user/K-UI-NeXT/build/b1-41d5b94ad737; G=$S/cdaudio-20nov/games
echo "reader $(sha256sum $B/retail-toy-test-105.kui | cut -c1-64) $(stat -c %s $B/retail-toy-test-105.kui) bytes"
grep "PASS native test reader VGA" $S/pw/logs/pool-watch.log
echo "== check 2"
for d in $B1 $B; do echo "$(basename $d): lease $(sh-elf-nm $d/stage.elf | grep isolation_lease_bytes | cut -c1-8)," \
  "worker span $(grep -o '__kui_native_worker_span = .\{0\}' $d/native-worker.map >/dev/null; grep -E '__kui_native_worker_span = ' $d/native-worker.map | awk '{print $1}')," \
  "bss end $(grep -E '__vmu_native_worker_bss_end = ' $d/native-worker.map | awk '{print $1}')," \
  "stack bottom $(grep -E '__vmu_native_worker_stack_bottom = ' $d/native-worker.map | awk '{print $1}')," \
  "worker end $(grep -E '__vmu_native_worker_end = ' $d/native-worker.map | awk '{print $1}')," \
  "live end $(sh-elf-nm $d/stage.elf | awk '/__retail_stage_live_end/{print $1}') limit $(sh-elf-nm $d/stage.elf | awk '/__retail_stage_live_limit/{print $1}')"; done
strings $B/stage.bin | grep -E "KIB VMU|POOL WATCH|COLD 45"
echo "== check 3"
GW=$(sh-elf-nm $B/native-worker.elf | awk '/ _kui_toy_pool_watch_hook$/{print $1}')
python3 -c "
import struct;w=struct.unpack('<20I',open('$B/native-worker.bin','rb').read(80))
print('exports %08X v%d %d bytes; allocation_failure_hook slot %08X; gateway symbol $GW'%(w[0],w[1],w[2],w[18]))"
$S/pw/check3/check3 $GW 8c100000 8ce80020 $G/1033-HDR-0126-SAKATUKUTOKUDAIGO/1ST_READ.BIN $G/1035-HDR-0183-SAKATUKUTOKUDAIGO2/1ST_READ.BIN
echo "== check 4: the linked gateway, then Sakatsuku 2's own tail"
sh-elf-objdump -d $B/native-worker.elf | awk '/<_kui_toy_pool_watch_hook>:/,/^$/'
dd if=$G/1035-HDR-0183-SAKATUKUTOKUDAIGO2/1ST_READ.BIN of=$S/pw/tail2.bin bs=1 skip=$((0x8c01eaba-0x8c010000)) count=26 status=none
dd if=$G/1033-HDR-0126-SAKATUKUTOKUDAIGO/1ST_READ.BIN of=$S/pw/tail1.bin bs=1 skip=$((0x8c01eaba-0x8c010000)) count=26 status=none
cmp -s $S/pw/tail1.bin $S/pw/tail2.bin && echo "(Sakatsuku 1's tail bytes are the same)"
echo "Sakatsuku's own tail at 8C01EABA, 26 bytes, sha256 $(sha256sum $S/pw/tail2.bin | cut -c1-64)"
python3 -I -c "import sys,struct;w=struct.unpack('<13H',open(sys.argv[1],'rb').read())
g=[0x0302,0x6073,None,0xc90f,0x4008,0x2329,0x4008,0x203b,0x400e,0xe000,0x7f04,0x000b,0x6ef6]
print('its 13 halfwords equal the gateway\'s replay from stc sr,r3 to mov.l @r15+,r14, apart from the mask load (mov.w %04x there):'%w[2],'yes' if all(a==b for a,b in zip(w,g) if b is not None) else 'NO')" $S/pw/tail2.bin
echo "== the stage's self-test call"
sh-elf-objdump -d $B/stage.elf | awk '/<_native_pool_watch_install>:/,/^$/' | grep -B3 -A2 "jsr	@r2"
