#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The start-up model (emu.c of docs/evidence/cdda-f1-study-2026-12-11 with step 0's changes)
# on one of the large programs: the game's own code runs on the host, the disc answers with
# file sizes only, and the reader's memory is taken from the pool the way its stage takes it.
#   B2_CORPUS=DIR EMU=PATH/emu_r3s SIZES=DIR OUT=DIR model.sh ID LEASE [NAME=BYTES] [PATCH...]
# ID     1098 | 424 | 581 | 582 | 662
# LEASE  0 | 37000 | 47000
# NAME=BYTES  answer another size for one file (581 with ENGLISH.OSB=1128064 stands for Italian)
# PATCH  ADDRESS:OLD:NEW, one halfword of a scratch copy of the program, all hex
set -eu
: "${B2_CORPUS:?}" "${EMU:?}" "${SIZES:?}" "${OUT:?}"
id=$1 lease=$2; shift 2
case $id in
1098) ret=8c01494a al=8c0b4d0e fr=8c0b4dc0 init=8c0b4c60 pool=b3bc20 file=1ST_READ.BIN
      skip=8c0b24f2=0,8c0b33de=0,8c0b3864=1,8c0bae7a=0,8c0bac2c=0,8c034290=0 fs=8c0b3b96,8c0b3544 ;;
424)  ret=8c0149f6 al=8c0ba7ce fr=8c0ba880 init=8c0ba720 pool=b3ade0 file=1ST_READ.BIN
      skip=8c0b7fb2=0,8c0b8e9e=0,8c0b9324=1 fs=8c0b9656,8c0b9004 ;;
581)  ret=8c050230 al=8c096e4e fr=8c096f00 init=8c096da0 pool=504ee0 file=1ST_READ.BIN
      skip=8c094632=0,8c09551e=0,8c0959a4=1,8c04e61a=0,8c04eea0=0 fs=8c095cd6,8c095684 ;;
582)  ret=8c05032c al=8c096f4e fr=8c097000 init=8c096ea0 pool=5039c0 file=1ST_READ.BIN
      skip=8c094732=0,8c09561e=0,8c095aa4=1,8c04e716=0,8c04ef9c=0 fs=8c095dd6,8c095784 ;;
662)  ret=8c010294 al=8c072e26 fr=8c072ef4 init=8c072d44 pool=230a80 file=101.BIN
      skip=ffffffff=0 fs=ffffffff,ffffffff ;; # only up to the heap start: STEPS=8000000, no lease
*) echo "no such program here" >&2; exit 2 ;;
esac
dir=$(ls -d "$B2_CORPUS"/games/$id-*)
mkdir -p "$OUT"
prog="$dir/$file" sizes="$SIZES/$id.sizes" tag=$id-$lease
for a in "$@"; do
  case $a in
  *=*) n=${a%%=*} b=${a#*=}
       python3 -I - "$sizes" "$OUT/$tag.sizes" "$n" "$b" <<'P'
import sys
src, dst, name, size = sys.argv[1:]
n = 0; out = []
for l in open(src):
    if name.lower() in l.lower():
        p = l.split(); i = [k for k, w in enumerate(p) if w.isdigit()][-1]; p[i] = size; l = ' '.join(p) + '\n'; n += 1
    out.append(l)
assert n == 1, n
open(dst, 'w').writelines(out)
P
       sizes="$OUT/$tag.sizes" ;;
  *:*:*) python3 -I - "$prog" "$OUT/$tag.bin" "$a" <<'P'
import struct, sys
b = bytearray(open(sys.argv[1], 'rb').read())
a, old, new = (int(x, 16) for x in sys.argv[3].split(':'))
o = a - 0x8c010000
assert struct.unpack_from('<H', b, o)[0] == old, 'old value differs'
struct.pack_into('<H', b, o, new)
open(sys.argv[2], 'wb').write(b)
P
       prog="$OUT/$tag.bin" ;;
  esac
done
env=()
if [ "$lease" != 0 ]; then
  ph=$(printf '%x' $((0x$pool - 0x$lease - 0x40)))
  env+=("EMU_LEASE=$ret,$al,$fr,$ph,$lease")
fi
env "${env[@]}" EMU_TRACE=1 EMU_FSFLAG=4c EMU_ALLOCLOG=$al,$fr EMU_SKIP=$skip \
  EMU_HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000 \
  EMU_FS=$fs,"$sizes" "$EMU" "$dir/IP.BIN" "$prog" "${STEPS:-200000000}" "$init" >"$OUT/$tag.json" 2>"$OUT/$tag.err" || true
echo "== $id, lease $lease $*"
python3 -I "$(dirname "$0")/runs.py" "$OUT/$tag.json" "$OUT/$tag.err" "${MAX:-60}"
rm -f "$OUT/$tag.bin"
