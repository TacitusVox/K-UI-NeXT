#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 3, the room study (docs/cdda-f1-later-round-3-room.md): one K-UI build's layout.
# Run in a worktree after `bash tools/build_distribution_gui.sh --candidate`. Packages runtime.kui (gui.sh's
# recipe), copies it to boot.kui, and prints: the LOAD segments, the sections, the .sub0 slot, the heap start
# (`end`), the first segment's slack below the next 0x2000 boundary, runtime.kui's header, and the room left under
# runtime_package.py's two limits (payload 4 MiB, memory 8 MiB).
# usage: measure.sh WORKTREE
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
cd "${1:?worktree}" || exit 1
E=build/kui-runtime.elf; B=$(git rev-parse --short=12 HEAD)
echo "worktree $(pwd); HEAD $(git rev-parse HEAD); tracked changes $(git status --porcelain --untracked-files=no | wc -l)"
git diff --stat | sed 's/^/  diff: /'
python3 tools/runtime_package.py build $E runtime.kui --build-id $B > /dev/null || echo "runtime_package build FAILED"
cp runtime.kui boot.kui
echo "-- sh-elf-readelf -lW (LOAD and TLS)"
sh-elf-readelf -lW $E | awk '$1=="LOAD"||$1=="TLS"'
sh-elf-readelf -lW $E | sed -n '/Section to Segment/,$p'
echo "-- allocated sections (sh-elf-readelf -SW)"
sh-elf-readelf -SW $E | awk '/\] \.(text|init|fini|rodata|eh_frame|tbss|ctors|dtors|data|got|bss) /'
echo "-- map: .sub0 slot and the first .init line"
grep -m1 -A0 '^\.sub0 ' build/kui-runtime.map; grep -m1 '^\.init ' build/kui-runtime.map
echo "-- symbols"
sh-elf-nm $E | awk '$2 ~ /^[A-Z]$/ && ($3=="_end"||$3=="end"||$3=="__sub0_start"||$3=="__sub9_end"||$3=="_etext"||$3=="__bss_start"||$3=="_edata") {print "  "$3" "$1}'
python3 -I - $E <<'PY'
import subprocess, sys
out = subprocess.run(['sh-elf-readelf', '-lW', sys.argv[1]], capture_output=True, text=True).stdout
L = [l.split() for l in out.splitlines() if l.split()[:1] == ['LOAD']]
a0, f0 = int(L[0][2], 16), int(L[0][4], 16)
end0 = a0 + f0
nxt = (end0 + 0x1fff) & ~0x1fff
print('first segment ends %08X; next 0x2000 boundary %08X; slack %d bytes' % (end0, nxt, nxt - end0))
mem_end = max(int(l[2], 16) + int(l[5], 16) for l in L)
file_end = max(int(l[2], 16) + int(l[4], 16) for l in L)
print('memory end %08X; file end %08X' % (mem_end, file_end))
print('payload %d bytes; room under the 4 MiB payload limit %d' % (file_end - 0x8c010000, 4*1024*1024 - (file_end - 0x8c010000)))
print('memory %d bytes; room under the 8 MiB memory limit %d (limit address 8C810000)' % (mem_end - 0x8c010000, 8*1024*1024 - (mem_end - 0x8c010000)))
PY
echo "-- runtime.kui"
ls -l runtime.kui boot.kui | awk '{print "  "$5" "$9}'
cmp runtime.kui boot.kui && echo "  boot.kui = runtime.kui"
sha256sum runtime.kui | sed 's/^/  /'
python3 tools/runtime_package.py verify runtime.kui
