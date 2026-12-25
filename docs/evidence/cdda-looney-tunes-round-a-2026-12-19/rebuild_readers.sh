#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Step 0, question 1: every reader K-UI 3b9385f0698b binds, rebuilt by its recipe in the given tree (the scratch
# tree with the round's two K-UI rules), as ../cdda-combined-19dec's build: the standard, Expendable and CART
# readers, kits C, D, F, G, H, I, J and L, and trial reader V. Prints each packaged file's SHA-256, to compare with
# the delivered files. Host only. usage: rebuild_readers.sh TREE LOG_DIR
T=$(readlink -f "${1:?}"); LG=$(mkdir -p "${2:?}" && readlink -f "$2")
P=docs/evidence/cdda-stream-ports-round-1/build.sh
E1B="TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1 TOY_ZERO_TAIL_CACHED=1 TOY_ROUTE_BIND_CACHED=1 TOY_EARLY_P2_FORM3=1"
export MAKEFLAGS=-j4 PYTHONDONTWRITEBYTECODE=1
cd "$T" || exit 1
echo "tree $(git rev-parse HEAD) worktree changes $(git status --porcelain --untracked-files=no | wc -l)"
REPO=$T bash $P build/r-std 78b9fec622e6 $E1B TOY_EXIT_J=1 TOY_R3_ROWS=1 > $LG/std.log 2>&1 || echo FAIL std
REPO=$T bash $P build/r-exp 1ad3ccc4bb61 $E1B TOY_DIRECT_TAIL=1 TOY_CART_LEASE=1 TOY_EXP_LEASE=1 > $LG/exp.log 2>&1 || echo FAIL exp
REPO=$T bash $P build/r-cart be05b52800ec TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_GD_STOP_PAGE=1 TOY_CART_LEASE=1 > $LG/cart.log 2>&1 || echo FAIL cart
for spec in D:1926a68fb9b8:TOY_LONG_MAP=1 F:0ccfad3329b7:TOY_VPOINT=1 G:b3ece7eaa825:TOY_BURRRN=1 H:b945d92b2d6a:TOY_V8J=1 I:3a739b73687d:TOY_F3_TAILS=1 C:03257f9f6577:TOY_LAKE13=1 J:f9f17ea86b5e:TOY_AIRFORCE=1 L:c40c5bbee67a:TOY_REDLINE=1; do
  K=${spec%%:*}; r=${spec#*:}; REV=${r%%:*}; X=${r#*:}
  REPO=$T bash $P build/r-$K $REV $E1B $X > $LG/$K.log 2>&1 || echo FAIL $K
done
REPO=$T bash $T/docs/evidence/cdda-group-e-round-3/build_v.sh build/r-V eefb4ae97ab7 > $LG/V.log 2>&1 || echo FAIL V
for n in std exp cart D F G H I C J L V; do printf '%-5s %s\n' $n "$(sha256sum < build/r-$n/retail-toy-test-105.kui 2>/dev/null | cut -c1-64)"; done
