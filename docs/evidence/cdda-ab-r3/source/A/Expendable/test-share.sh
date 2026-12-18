#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
set -euo pipefail
D=$(dirname "$(realpath "$0")")
S=$(realpath "$1")
shift
test "$#" -ge 1
W=$(mktemp -d)
trap 'rm -rf -- "$W"' EXIT
export PATH="$S/.deps/sh-elf/bin:$PATH" PYTHONDONTWRITEBYTECODE=1
T="$S/tests/test_toy_cdda_share_linked.py"
patch -s -o "$W/test_share.py" "$T" < "$D/share-literal-pools.patch"
PYTHONPATH="$W" python3 -B - <<'PY'
from test_share import literal_tails
assert __debug__
f={'_test':(0x8c000000,12)}
rows=['8c000000: mov.l 8c000008,r1', '8c000002: nop', '8c000004: rts',
      '8c000006: nop', '8c000008: mov.l 8c0000f0,r1', '8c00000a: nop']
assert literal_tails(rows,f)=={0x8c000008,0x8c00000a}
assert not literal_tails(rows[1:],f)
assert not literal_tails(rows[:2]+rows[3:],f)
assert not literal_tails(rows[:3]+rows[4:],f)
assert not literal_tails(rows+['8c00000c: bsr 8c000006'],f)
assert not literal_tails(rows+['8c00000c: bf.s 8c000008'],f)
assert not literal_tails(rows+['ac00000c: bra ac00000a'],f)
assert not literal_tails(rows,{**f,'_alt':(0x8c000008,4)})
print('Literal pool example and seven negative controls passed')
PY
for dir in "$@"; do
    worker="$dir/native-worker.elf"
    echo "Worker SHA-256 $(sha256sum "$dir/native-worker.bin" | cut -d' ' -f1)"
    echo "Original detector"
    if ! python3 -B "$T" "$worker" >"$W/old"; then
        grep -q '^FAIL room round 2 (SHARE), linked:' "$W/old"
    fi
    cat "$W/old"
    echo "Revised detector"
    python3 -B "$W/test_share.py" "$worker" --self-test |tail -1
done
