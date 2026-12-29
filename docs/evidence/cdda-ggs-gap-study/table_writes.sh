#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Which code of the sample disc writes the interrupt table's entries of timers 1 and 2, at the start and in seven scenes.
# usage: table_writes.sh OUT GAME   (OUT: a folder ../cdda-ggs-guard-build/startup_model.sh has filled; GAME: the
# folder with the game's own IP.BIN and 1ST_READ.BIN). Prints addresses and values only. Keep OUT out of the repository.
set -e
O=$(readlink -f "$1"); G=$(readlink -f "$2"); W=$(mktemp -d)
python3 - "$O/emu.c" "$W/emu.c" <<'Q'
import sys
s=open(sys.argv[1]).read(); old="watch_w[i][k].pc=pc;}++watch_w[i][k].n;}"
assert s.count(old)==1
s=s.replace(old,old[:-1]+'fprintf(stderr,"W %08x = %08x pc %08x pr %08x step %llu\\n",p,v,pc,pr,(unsigned long long)steps);}')
open(sys.argv[2],'w').write(s)
Q
cc -O2 -w -o "$W/emu" "$W/emu.c"
export EMU_SKIP=8c0ccc20=1,8c080490=0,8c080d20=0,8c0806a0=0,8c081210=0,8c0d07c0=0,8c0c1c00=0,8c0b06d4=0,8c0b06a4=0,8c0b06bc=0,8c07ad00=10000
export EMU_HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000,ffa00040=00008201,a05f688c=00000000
export EMU_JUMP=8c079c50=8c0c3c40 EMU_VB=8c0c3c40,8c13a500 EMU_FS=8c0b05be,8c0afe06,$O/files.txt EMU_FSFLAG=4c EMU_EDITS=$O/edits.txt EMU_WATCH=8c00f644,8c00f648
for k in 5 b c d e 10 11; do
  ( EMU_SET=8c06b7d8,8c09d088,$k "$W/emu" "$G/IP.BIN" "$G/1ST_READ.BIN" 900000000 8c01014c,8c000002 100000000 2>&1 >/dev/null | grep -a '^W ' > "$W/$k" ) &
done; wait
for k in 5 b c d e 10 11; do echo "scene $k"; cat "$W/$k"; done
