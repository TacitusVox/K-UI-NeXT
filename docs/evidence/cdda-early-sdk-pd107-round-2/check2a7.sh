#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Early SDK pd 1.07 round 2 (docs/cdda-early-sdk-pd107-spec.md 5), checks 2a and 7. Authored models.
# 2a: tests/test_native_sdk_sci_early_family.c. The fixture's source is Monaco Grand Prix (US) (the reviewed
#     initializer and install routine), the loop fixture CART Flag to Flag (U) (--loop), the unrolled fixture PenPen
#     TriIcelon (J) 868 (--unrolled). Built from this tree with the unrolled switch on, with only the loop switch, and
#     with neither; the CART fix's test and source (BASE, a clean worktree at 8f3c7cac) with and without the loop
#     switch, whose existing-case counts the new test's builds must equal.
# 7:  tests/test_native_pd107_hook_tail.py on the new reader's linked worker (NEW_BUILD/native-worker.elf).
# usage: sh check2a7.sh GAMES OUT BASE NEW_BUILD   (run from the repository root)
set -u
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
G=$1; O=$2; BASE=$3; NB=$4; mkdir -p "$O"
prog() { python3 -I -c "import sys;print(open(sys.argv[1],'rb').read(0x70)[0x60:0x70].decode().strip())" "$G/$1/IP.BIN"; }
M="$G/752-17701N-MONACO-GRAND-PRIX/$(prog 752-17701N-MONACO-GRAND-PRIX)"; C="$G/455-MK-51007-CART-RACING/$(prog 455-MK-51007-CART-RACING)"
P="$G/868-T17001M-PENPEN-TRIICELON/$(prog 868-T17001M-PENPEN-TRIICELON)"
D="-DKUI_NATIVE_SDK_SCI_STRUCTURAL=1 -DKUI_NATIVE_EARLY_SDK=1"; F="-std=c11 -O2 -Wall -Wextra -Werror"
L=-DKUI_NATIVE_SCI_EARLY_LOOP=1; U=-DKUI_NATIVE_SCI_EARLY_UNROLLED=1
T="src/core/native_sdk_sci_route.c src/core/native_sdk_sci_family.c src/core/hash.c src/core/data.c"
cc $F $D $L $U -I include -I src/core tests/test_native_sdk_sci_early_family.c $T -o "$O/unrolled"
cc $F $D $L -I include -I src/core tests/test_native_sdk_sci_early_family.c $T -o "$O/loop"
cc $F $D -I include -I src/core tests/test_native_sdk_sci_early_family.c $T -o "$O/off"
cc $F $D $L -I $BASE/include -I $BASE/src/core $BASE/tests/test_native_sdk_sci_early_family.c \
  $(for s in $T; do echo $BASE/$s; done) -o "$O/base_loop"
cc $F $D -I $BASE/include -I $BASE/src/core $BASE/tests/test_native_sdk_sci_early_family.c \
  $(for s in $T; do echo $BASE/$s; done) -o "$O/base_off"
echo "\$ 2a: test (unrolled on) MONACO --loop CART --unrolled PENPEN-868"; "$O/unrolled" "$M" --loop "$C" --unrolled "$P"; echo rc=$?
echo "\$ 2a: test (loop only) MONACO --loop CART"; "$O/loop" "$M" --loop "$C"; echo rc=$?
echo "\$ 2a: base test and source (loop) MONACO --loop CART"; "$O/base_loop" "$M" --loop "$C"; echo rc=$?
echo "\$ 2a: test (switches off) MONACO"; "$O/off" "$M"; echo rc=$?
echo "\$ 2a: base test and source (switches off) MONACO"; "$O/base_off" "$M"; echo rc=$?
echo "\$ 7: test_native_pd107_hook_tail.py $NB/native-worker.elf"; python3 tests/test_native_pd107_hook_tail.py "$NB/native-worker.elf"; echo rc=$?
