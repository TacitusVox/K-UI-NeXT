#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Early SDK CART fix (docs/cdda-early-sdk-cart-spec.md 4.2), check 3: tests/test_native_sdk_sci_early_family.c.
# The fixture's source is Monaco Grand Prix (US) (the reviewed initializer and install routine); with the switch on,
# the loop fixture takes syInt 1.05's routine and initializer from CART Flag to Flag (U) (--loop). Built from this
# repository with the switch on and off, and the base's test and source (BASE, a clean worktree at the base commit)
# with the switch off, whose existing-case count the new test's off build must equal.
# usage: sh check3.sh GAMES OUT BASE   (run from the repository root)
set -eu
G=$1; O=$2; BASE=$3; mkdir -p "$O"
prog() { python3 -I -c "import sys;print(open(sys.argv[1],'rb').read(0x70)[0x60:0x70].decode().strip())" "$G/$1/IP.BIN"; }
M="$G/752-17701N-MONACO-GRAND-PRIX/$(prog 752-17701N-MONACO-GRAND-PRIX)"; C="$G/455-MK-51007-CART-RACING/$(prog 455-MK-51007-CART-RACING)"
D="-DKUI_NATIVE_SDK_SCI_STRUCTURAL=1 -DKUI_NATIVE_EARLY_SDK=1"; F="-std=c11 -O2 -Wall -Wextra -Werror"
T="src/core/native_sdk_sci_route.c src/core/native_sdk_sci_family.c src/core/hash.c src/core/data.c"
cc $F $D -DKUI_NATIVE_SCI_EARLY_LOOP=1 -I include -I src/core tests/test_native_sdk_sci_early_family.c $T -o "$O/early_on"
cc $F $D -I include -I src/core tests/test_native_sdk_sci_early_family.c $T -o "$O/early_off"
cc $F $D -I $BASE/include -I $BASE/src/core $BASE/tests/test_native_sdk_sci_early_family.c \
  $(for s in $T; do echo $BASE/$s; done) -o "$O/early_base_off"
echo "\$ test (switch on) MONACO --loop CART"; "$O/early_on" "$M" --loop "$C"; echo rc=$?
echo "\$ test (switch off) MONACO"; "$O/early_off" "$M"; echo rc=$?
echo "\$ base test and source (switch off) MONACO"; "$O/early_base_off" "$M"; echo rc=$?
