#!/bin/bash
# 7.1 same-object row: sci3.c before (b40b84d9) and after commit 1 (66d5cf58, the amended commit 1), each recipe's own compile
# command (scripts/same_object.py of docs/evidence/cdda-sci3-port), and with each option on where it builds.
set -u
SP=$1; W=/home/user/K-UI-NeXT/.claude/worktrees/sci3cd; cd $W
export PATH=$W/.deps/sh-elf/bin:$PATH
SO=$W/docs/evidence/cdda-sci3-port/scripts/same_object.py
B=$SP/so/sci3-before.c; A=$SP/so/sci3-after.c
run() { # name log object extra...
  name=$1; log=$2; obj=$3; shift 3
  out=$(python3 $SO $log $obj $SP/so/obj/$name before=$B after=$A -- "$@" 2>&1); rc=$?
  b=$(echo "$out" | awk '$1=="before"{print $2" "$3}'); a=$(echo "$out" | awk '$1=="after"{print $2" "$3}')
  if [ $rc = 0 ] && [ -n "$b" ] && [ "$b" = "$a" ]; then v=same; else v=DIFFERS; fi
  printf '%-7s %-34s before %-22s after %-22s %s\n' "$v" "$name" "$b" "$a" "$*"
  [ $rc = 0 ] || echo "$out" | tail -3
}
SA=build/so-sa/resident/src/experimental/sci3/sci3.o
LP=build/so-lp/resident/src/experimental/sci3/sci3.o
PH=build/retail/sci/src/experimental/sci3/sci3.o
T84=build/cmp-t84/resident/src/loader/sci_stream.o
run standalone           $SP/so/sa.txt  $SA
run standalone+SLICE     $SP/so/sa.txt  $SA -DKUI_SCI3_SLICE=1
run standalone+REVIVE    $SP/so/sa.txt  $SA -DKUI_SCI3_REVIVE=1
run standalone+REVIVE+SLICE $SP/so/sa.txt $SA -DKUI_SCI3_REVIVE=1 -DKUI_SCI3_SLICE=1
run background-lending   $SP/so/t84.txt $T84 -DKUI_SCI3=1
run background-lending+SLICE $SP/so/t84.txt $T84 -DKUI_SCI3=1 -DKUI_SCI3_SLICE=1
run lite-paced           $SP/so/lp.txt  $LP
run lite-paced+RETRY     $SP/so/lp.txt  $LP -DKUI_SCI3_RETRY=1
run physical-sci4=0      $SP/so/ph0.txt $PH
run physical-sci4=0+RETRY $SP/so/ph0.txt $PH -DKUI_SCI3_RETRY=1
run physical-sci4=1      $SP/so/ph1.txt $PH
run physical-sci4=1+RETRY $SP/so/ph1.txt $PH -DKUI_SCI3_RETRY=1
