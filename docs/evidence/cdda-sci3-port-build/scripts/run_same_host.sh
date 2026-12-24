#!/bin/bash
# 7.1 same-object row, the host builds: sci3.c before and after commit 1 with each build's flags of
# tests/run_sci3.sh (host compiler, its FLAGS), objdump of code, data and relocations compared.
SP=$1; W=/home/user/K-UI-NeXT/.claude/worktrees/sci3cd; cd $W
CC=${HOST_CC:-cc}
FLAGS="-std=c11 -O1 -Wall -Wextra -Werror -Wpedantic -fno-omit-frame-pointer" # run_sci3.sh FLAGS less -g and the sanitizers, whose data hold source line numbers
INC="-I$W/include -I$W/src/loader"
NS="-DSCI3_HOST -DSCI3_HOST_STREAM"; NL="-DKUI_VMU_NATIVE_PERSISTENT_PROBE=1 -DLOAN_CHECK"
NP="-DSCI3_HOST -DKUI_VMU_NATIVE_PERSISTENT_PROBE=1 -DKUI_NATIVE_VMU_SCI_RX_PACED=1 -DPACED_CHECK -DLOAN_CHECK"; NO="-DSCI3_HOST"
O=$SP/so/host; mkdir -p $O
one() { name=$1; flags=$2; h=""
  for v in before after; do
    $CC $FLAGS $flags $INC -c $SP/so/sci3-$v.c -o $O/$name-$v.o || { echo "FAILED  $name $v"; return; }
    h="$h $(objdump -d -r -s $O/$name-$v.o | tail -n +3 | sed "s#sci3-$v#sci3-X#g" | sha256sum | cut -c1-16)"; done
  set -- $h; [ "$1" = "$2" ] && v=same || v=DIFFERS
  printf '%-7s %-24s %s %s  %s\n' $v $name $1 $2 "$flags"; }
one stream-new "$NS"; one stream-new-loan "$NS $NL"; one stream-new-slice "$NS -DKUI_SCI3_SLICE=1"
one stream-new-loan-slice "$NS $NL -DKUI_SCI3_SLICE=1"; one stream-new-revive "$NS -DKUI_SCI3_REVIVE=1"
one stream-new-slice-revive "$NS -DKUI_SCI3_SLICE=1 -DKUI_SCI3_REVIVE=1"
one block-new-vmu "$NP"; one block-new-off "$NO"; one block-new-vmu-retry "$NP -DKUI_SCI3_RETRY=1"
one block-new-off-retry "$NO -DKUI_SCI3_RETRY=1"; one block-sci4-vmu "$NP -DKUI_SCI4=1"
one block-sci4-vmu-retry "$NP -DKUI_SCI4=1 -DKUI_SCI3_RETRY=1"; one block-sci4-off "$NO -DKUI_SCI4=1"
one block-sci4-off-retry "$NO -DKUI_SCI4=1 -DKUI_SCI3_RETRY=1"
