# build.sh : K-UI's hand-over code with the study's rows, for this machine: stage (as the code is now), stageown (the 60 Hz list applied with the row's own size, as the memory list already is)
set -e
T=${1:-/root/w/kn};W=/tmp/eu/stage;cd $T
SW=$(grep -ho "KUI_NATIVE_[A-Z0-9_]*\|KUI_LOW_KEEP_[A-Z0-9_]*" include/kui/game_memory_fit_catalog.inc include/kui/game_low_keep_catalog.inc include/kui/game_port_split_catalog.inc include/kui/game_tv60_catalog.inc | sort -u | sed 's/^/-D/;s/$/=1/' | tr '\n' ' ')
F="$SW $(cat /tmp/eu/hooks/flags.txt)"
mkdir -p $W/o $W/own
for s in vmu_native_program vmu_native_patch vmu_native_exit vmu_native_heap hash data; do cc -std=c11 -O2 -Iinclude $F -c src/core/$s.c -o $W/o/$s.o 2>/dev/null & done; wait
python3 - <<'P'
s=open('src/loader/native_game_vga_stage.inc').read()
a='''        kui_game_tv60_apply(native_tv60_profile, (uint8_t *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,
            exec_bytes, boot_crc);'''
assert s.count(a)==1
open('/tmp/eu/stage/own/native_game_vga_stage.inc','w').write(s.replace(a,a.replace('exec_bytes','native_tv60_profile->bytes')))
P
G="-std=gnu11 -O1 -I/tmp/eu/rows/inc $F -DKUI_GAME_TV60=1 -DKUI_GAME_MEMORY_FIT=1 -DKUI_GAME_MEMORY_FIT_OWN_SIZE=1 -DKUI_GAME_LOW_KEEP=1 -DKUI_GAME_PORT_SPLIT=1"
cc $G -Isrc/loader -o $W/stage $W/stage.c $W/o/*.o
cc $G -I$W/own -Isrc/loader -o $W/stageown $W/stage.c $W/o/*.o
ls -la $W
