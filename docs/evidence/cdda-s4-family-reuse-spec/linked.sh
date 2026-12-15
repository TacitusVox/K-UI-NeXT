#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# S4 spec step 0 (docs/cdda-s4-family-reuse-spec.md 3.3, 5.3): reads the prototype's linked stage (our own build).
# OFF and ON as for room.sh. Prints: which routine the bind calls for the discovery and what it passes; the waiting
# route's head (the test of the record and the finder's call); and the low reader's SDK descriptor (its callback,
# which the discovery's argument check bounds to 8C004000..8C007BA0).
# usage: linked.sh OFF ON
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
A=$(readlink -f ${1:?}); B=$(readlink -f ${2:?})
for d in $A $B; do echo "== $(basename $d)"
  for f in _native_sdk_sci_route_bind _native_sdk_sci_route_wait; do
    set -- $(sh-elf-nm -S $d/stage.elf | awk -v n=$f '$4==n {print $1, $2}')
    s=$((16#$1)); e=$((s + 16#$2))
    echo "-- $f at $1, $((16#$2)) bytes; its calls to the two searches:"
    sh-elf-objdump -d --no-show-raw-insn $d/stage.elf --start-address=$s --stop-address=$e | \
      grep -E "<_kui_native_sdk_sci_(family_find|route_discover[a-z_]*)>" | sed 's/^ */    /'
  done
  w=$(sh-elf-nm $d/stage.elf | awk '$3=="_native_sdk_sci_route_wait" {print $1}')
  echo "-- the waiting route's first 26 instructions:"
  sh-elf-objdump -d --no-show-raw-insn $d/stage.elf --start-address=$((16#$w)) --stop-address=$((16#$w + 52)) | \
    grep -E '^ *8c' | sed 's/^ */    /'
  python3 -I - $d/resident-sci.bin <<'PY'
import struct, sys
b = open(sys.argv[1], 'rb').read(); d = struct.unpack_from('<I', b, 36)[0]; o = d - 0x8c004000
m, v, n, cb, rs = struct.unpack_from('<5I', b, o)
print('-- low reader: descriptor %08x magic %08x version %d bytes %d callback %08x (in 8C004000..8C007BA0, even: %s)'
      % (d, m, v, n, cb, 0x8c004000 <= cb < 0x8c007ba0 and not cb & 1))
PY
done
