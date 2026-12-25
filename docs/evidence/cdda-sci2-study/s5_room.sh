#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The CD music study of SCI2 (docs/cdda-sci2-study.md): the delivered CD music reader S5 (713ffc33dbcf), rebuilt
# in scratch by its own recipe (run.sh), checked against the delivered bytes, then its free room and what its card
# code is made of (attribute.py over the low resident and the auxiliary). Only reads the build folder.
# usage: s5_room.sh BUILD   (BUILD: the rebuilt tree's build/s5-new)
B=${1:?build folder}; H=$(cd "$(dirname "$0")" && pwd)
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
DELIVERED=74aeedcafe33e88598fbf294e4dd2081b4194f4d17e3ae1764236f8f4a15f369  # docs/cdda-s5-cached-route-bind-delivery.md
got=$(sha256sum "$B/retail-toy-test-105.kui" | cut -d' ' -f1)
echo "rebuilt reader SHA-256 $got: $([ "$got" = "$DELIVERED" ] && echo 'equals the delivered retail-native-cdda.kui (713ffc33dbcf)' || echo 'DIFFERS from the delivered reader')"
for f in native-worker.bin native-ra-aux.bin resident-sci.bin resident-legacy.bin stage.bin; do
  printf '   %-20s %7d bytes\n' $f $(stat -c %s "$B/$f"); done
python3 -I - "$B" <<'PY'
import re, subprocess, sys
b = sys.argv[1]
def syms(elf):
    out = subprocess.run(['sh-elf-nm', elf], capture_output=True, text=True, check=True).stdout
    return {p[2]: int(p[0], 16) for p in (l.split() for l in out.splitlines()) if len(p) == 3}
def secs(elf):
    out = subprocess.run(['sh-elf-readelf', '-SW', elf], capture_output=True, text=True, check=True).stdout
    found = {}
    for l in out.splitlines():
        m = re.match(r'\s*\[\s*\d+\]\s+(\S+)\s+\S+\s+([0-9a-f]+)\s+[0-9a-f]+\s+([0-9a-f]+)', l)
        if m: found[m.group(1)] = (int(m.group(2), 16), int(m.group(3), 16))
    return found
phys = lambda a: a & 0x1fffffff
s, x = syms(b + '/native-ra-aux.elf'), secs(b + '/native-ra-aux.elf')
front = x['.front'][1]
print('auxiliary: front page %d of 4096 used, %d free' % (front, 4096 - front))
print('auxiliary: code and constants end %08X, its stack (%d bytes) begins %08X: %d bytes free' %
      (s['__native_ra_image_end'], s['__native_ra_stack_bytes'], s['__native_ra_stack_bottom'],
       phys(s['__native_ra_stack_bottom']) - phys(s['__native_ra_image_end'])))
w = syms(b + '/native-worker.elf')
print('worker: span %d bytes; variables end %08X, its stack (%d bytes) begins %08X: %d bytes free' %
      (w['__kui_native_worker_span'], w['__vmu_native_worker_bss_end'],
       phys(w['__vmu_native_worker_stack_top']) - phys(w['__vmu_native_worker_stack_bottom']),
       w['__vmu_native_worker_stack_bottom'],
       phys(w['__vmu_native_worker_stack_bottom']) - phys(w['__vmu_native_worker_bss_end'])))
PY
echo "what the card code is made of (LTO; inlined code counts under its own file):"
python3 -I "$H/attribute.py" "$B/resident-sci.elf" "$B/native-ra-aux.elf" | sed "s|$B/||; s|/[^ ]*/src/|src/|"
