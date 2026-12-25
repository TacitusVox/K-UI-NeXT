#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The 15 delivered CD music readers without runs, rebuilt by their recipes and compared with
# ../cdda-run-fix/results/delivered-readers.txt. The recipes are those of ../cdda-sg2-round-1/build_readers.sh, with
# the later V' and S.
# usage: readers15.sh BUILD_ROOT   (a folder outside the tree; each build is removed once compared)
H=$(cd "$(dirname "$0")" && pwd); WT=$(git -C "$H" rev-parse --show-toplevel); O=${1:?usage: readers15.sh BUILD_ROOT}
E=$WT/docs/evidence; P=$E/cdda-stream-ports-round-1/build.sh; export REPO=$WT MAKEFLAGS=-j3 PYTHONDONTWRITEBYTECODE=1
E1B="TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1 TOY_ZERO_TAIL_CACHED=1 TOY_ROUTE_BIND_CACHED=1 TOY_EARLY_P2_FORM3=1"
cd "$WT" || exit 1; mkdir -p "$O"; bad=0
echo "commit $(git rev-parse HEAD) changes $(git status --porcelain --untracked-files=no | wc -l)"
one() { # NAME COMMAND...
  local n=$1 got want; shift
  "$@" > "$O/$n.log" 2>&1 < /dev/null
  got=$(sha256sum "$O/$n/retail-toy-test-105.kui" 2>/dev/null | cut -d' ' -f1)
  want=$(awk -v n="$n" '$1==n{print $2}' "$E/cdda-run-fix/results/delivered-readers.txt")
  if [ -n "$got" ] && [ "$got" = "$want" ]; then echo "same      $n"; else echo "DIFFERENT $n got $got want $want"; bad=1; fi
  rm -rf "${O:?}/$n"
}
one std bash "$P" "$O/std" 78b9fec622e6 $E1B TOY_EXIT_J=1 TOY_R3_ROWS=1
one exp bash "$P" "$O/exp" 1ad3ccc4bb61 $E1B TOY_DIRECT_TAIL=1 TOY_CART_LEASE=1 TOY_EXP_LEASE=1
one cart bash "$P" "$O/cart" be05b52800ec TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_GD_STOP_PAGE=1 TOY_CART_LEASE=1
for s in D:1926a68fb9b8:TOY_LONG_MAP=1 F:0ccfad3329b7:TOY_VPOINT=1 G:b3ece7eaa825:TOY_BURRRN=1 H:b945d92b2d6a:TOY_V8J=1 I:3a739b73687d:TOY_F3_TAILS=1 C:03257f9f6577:TOY_LAKE13=1 J:f9f17ea86b5e:TOY_AIRFORCE=1 L:c40c5bbee67a:TOY_REDLINE=1; do
  IFS=: read -r k label x <<< "$s"; one "$k" bash "$P" "$O/$k" "$label" $E1B "$x"
done
one V bash "$E/cdda-group-e-round-3/build_v.sh" "$O/V" eefb4ae97ab7
one M bash "$E/cdda-sg2-round-1/build_m.sh" "$O/M" 914a28b493c2
one V2 bash "$E/cdda-viva-stack-build/build_v2.sh" "$O/V2" 639839a7adba
one S bash "$E/cdda-looney-tunes-l1-build/build_s.sh" "$O/S" 08d46058a9ed
exit $bad
