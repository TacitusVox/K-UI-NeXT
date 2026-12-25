#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Check 3: the sound-buffer study's start-up model (cdda-early-sdk-cart-sound-buffer-2026-12-13/run.sh)
# with the lease read from the built module's KUIVMT01 and KDR1DUAL records, CART and Super Speed Racing.
# The stage's three calls as the study models them: placeholder pool - lease - 0x40, the lease, then the
# placeholder's release.
# usage, from the repository root: sh model.sh <module.kui> <games> <out>   (<out> outside the repository)
set -eu
E=docs/evidence/cdda-early-sdk-cart-sound-buffer-2026-12-13
F=docs/evidence/cdda-f1-study-2026-12-11
M=$1 G=$2 O=$3
mkdir -p "$O"
L=$(python3 -I - "$M" <<'PY'
import struct, sys
m = open(sys.argv[1], 'rb').read()
d = struct.unpack_from('<8I', m, m.index(b'KDR1DUAL'))
t = struct.unpack_from('<8I', m, m.index(b'KUIVMT01'))
assert d[6] == t[5], (hex(d[6]), hex(t[5]))
print('%x' % d[6])
PY
)
echo "lease from the module: 0x$L (KDR1DUAL word 6 = KUIVMT01 word 5)"
python3 -I $E/make_emu_sound.py $F/emu.c "$O/emu_sound.c"
cc -O2 -w "$O/emu_sound.c" -o "$O/emu_sound"
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000
run() {
    name=$1 dir=$G/$2 brk=$3 skip=$4 alog=$5 lease=$6
    env EMU_HW=$HW EMU_SKIP=$skip EMU_ALLOCLOG=$alog EMU_LEASE=$lease \
        "$O/emu_sound" "$dir/IP.BIN" "$dir/1ST_READ.BIN" 400000000 "$brk" 33000000 \
        > "$O/$name.json" 2> "$O/$name.err" || true
}
C=455-MK-51007-CART-RACING
run cart-built $C 8c091748,8c0101cc,8c0293c2 8c08ff22=0 8c0917f6,8c0918a8 \
    8c01e158,8c0917f6,8c0918a8,$(printf '%x' $((0xc99be0 - 0x$L - 0x40))),$L
S=1280-HDR-0013-SUPER-SPEED-RACING
run ssr-built $S 8c0914c8,8c0101cc,8c029372 8c08fca2=0 8c091576,8c091628 \
    8c01e158,8c091576,8c091628,$(printf '%x' $((0xc99e60 - 0x$L - 0x40))),$L
python3 -I $E/summarize.py "$O" cart-built ssr-built
