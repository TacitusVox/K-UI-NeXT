#!/bin/sh
# dis.sh IMAGE START END  (addresses hex, 0x8c... form)
sh-elf-objdump -D -EL -b binary -m sh4 --adjust-vma=0x8c010000 --start-address=$2 --stop-address=$3 "$1" | tail -n +8
