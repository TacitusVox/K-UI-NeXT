#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Looney Tunes round A, check 2 (and the Viva stack spec's reader check): every reader K-UI binds, plus
# reader M (and V′ when VPRIME names its label), rebuilt in the clean worktree WT by its own recipe.
# usage: [VPRIME=LABEL] build_readers.sh WT LOGDIR
WT=$(readlink -f "$1"); LG=$(mkdir -p "$2" && readlink -f "$2")
P=docs/evidence/cdda-stream-ports-round-1/build.sh
E1B="TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1 TOY_ZERO_TAIL_CACHED=1 TOY_ROUTE_BIND_CACHED=1 TOY_EARLY_P2_FORM3=1"
export MAKEFLAGS=-j4 PYTHONDONTWRITEBYTECODE=1
cd $WT || exit 1
echo "tree $(git rev-parse HEAD) changes $(git status --porcelain --untracked-files=no | wc -l)"
REPO=$WT bash $P build/r-std 78b9fec622e6 $E1B TOY_EXIT_J=1 TOY_R3_ROWS=1 > $LG/std.log 2>&1 || echo FAIL std
REPO=$WT bash $P build/r-exp 1ad3ccc4bb61 $E1B TOY_DIRECT_TAIL=1 TOY_CART_LEASE=1 TOY_EXP_LEASE=1 > $LG/exp.log 2>&1 || echo FAIL exp
REPO=$WT bash $P build/r-cart be05b52800ec TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_GD_STOP_PAGE=1 TOY_CART_LEASE=1 > $LG/cart.log 2>&1 || echo FAIL cart
for spec in D:1926a68fb9b8:TOY_LONG_MAP=1 F:0ccfad3329b7:TOY_VPOINT=1 G:b3ece7eaa825:TOY_BURRRN=1 H:b945d92b2d6a:TOY_V8J=1 I:3a739b73687d:TOY_F3_TAILS=1 C:03257f9f6577:TOY_LAKE13=1 J:f9f17ea86b5e:TOY_AIRFORCE=1 L:c40c5bbee67a:TOY_REDLINE=1; do
  K=${spec%%:*}; r=${spec#*:}; REV=${r%%:*}; X=${r#*:}
  REPO=$WT bash $P build/r-$K $REV $E1B $X > $LG/$K.log 2>&1 || echo FAIL $K
done
REPO=$WT bash $WT/docs/evidence/cdda-group-e-round-3/build_v.sh build/r-V eefb4ae97ab7 > $LG/V.log 2>&1 || echo FAIL V
REPO=$WT bash $WT/docs/evidence/cdda-sg2-round-1/build_m.sh build/r-M 914a28b493c2 > $LG/M.log 2>&1 || echo FAIL M
L="std exp cart D F G H I C J L V M"
if [ -n "${VPRIME:-}" ]; then
  REPO=$WT bash $WT/docs/evidence/cdda-viva-stack-build/build_v2.sh build/r-V2 "$VPRIME" > $LG/V2.log 2>&1 || echo FAIL V2
  L="$L V2"
fi
for n in $L; do printf '%-5s %s\n' $n "$(sha256sum < build/r-$n/retail-toy-test-105.kui 2>/dev/null | cut -c1-64)"; done
echo DONE
