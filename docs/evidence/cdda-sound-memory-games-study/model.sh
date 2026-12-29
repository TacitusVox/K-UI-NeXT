#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Whole sound banks read a sector at a time, on a linked CD music reader in the SH-4 model of
# ../cdda-run-review/sim: against one large request, with the copy's interrupts open and masked, and beside music.
# usage: model.sh BUILD WORK > results/one-sector.txt
#   BUILD: a reader's build folder (resident-sci.elf, native-ra-aux.elf, native-worker.elf). KUI_SH: folder of sh-elf-nm.
set -euo pipefail
H=$(cd "$(dirname "$0")" && pwd); B=$(readlink -f "$1"); W=$2; NM=${KUI_SH:-/home/user/K-UI-NeXT/.deps/sh-elf/bin}/sh-elf-nm
mkdir -p "$W"; cp "$H"/../cdda-run-review/sim/*.[ch] "$H"/t_one*.c "$W/"; cd "$W"; : > sym.h
for x in "R resident-sci.elf" "A native-ra-aux.elf" "W native-worker.elf"; do
  set -- $x
  "$NM" "$B/$2" | awk -v P="$1" '$2 ~ /^[A-Za-z]$/ {n=$3; sub(/^_/,"",n); if(n ~ /^[A-Za-z_][A-Za-z0-9_]*$/ && !(n in s)) {s[n]=1; printf "#define %s_%s 0x%su\n",P,n,$1}}' >> sym.h
done
for t in t_basic t_onesector t_onemusic; do gcc -O2 -w -DSYMS='"sym.h"' cpu.c dev.c harness.c $t.c -lm -o $t; done
echo "== the model's own first test on this reader"; ./t_basic "$B" 2>&1 | tail -1 | cut -c1-160
for m in "300 0" "300 1" "1000 1" "2000 1"; do set -- $m; echo "== sound banks, copy $1 us a sector, interrupts masked: $2"; ./t_onesector "$B" 20 "$1" 600 "$2"; done
echo "== banks beside music that never stops (which a drive cannot do), 4 runs of 20 s"
for m in "" o; do echo "-- ${m:+a sector at a time}${m:-one request each}" | sed 's/timeo$/time/'; ./t_onemusic "$B" 1 4 20 "$m" | cut -d'|' -f1-2; done
