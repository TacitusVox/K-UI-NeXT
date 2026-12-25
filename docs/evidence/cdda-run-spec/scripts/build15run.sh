#!/bin/bash
# usage: build15run.sh WT RUN(0|1) [names...]   (scratch: sizes only; the 15 CD music recipes on the SCI3 test recipe)
WT=$(readlink -f "$1"); RUN=$2; shift 2
cd "$WT" || exit 1
source /home/user/K-UI-NeXT/.deps/kos/environ.sh >/dev/null 2>&1
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH PYTHONDONTWRITEBYTECODE=1 MAKEFLAGS=-j4
BASE="$(cat /home/user/scratch/wt-c1/docs/evidence/cdda-edc-study-2026-12-05/switches.txt) TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1"
E1B="TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1 TOY_ZERO_TAIL_CACHED=1 TOY_ROUTE_BIND_CACHED=1 TOY_EARLY_P2_FORM3=1"
declare -A X=(
 [std]="78b9fec622e6 $E1B TOY_EXIT_J=1 TOY_R3_ROWS=1"
 [exp]="1ad3ccc4bb61 $E1B TOY_DIRECT_TAIL=1 TOY_CART_LEASE=1 TOY_EXP_LEASE=1"
 [cart]="be05b52800ec TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_GD_STOP_PAGE=1 TOY_CART_LEASE=1"
 [D]="1926a68fb9b8 $E1B TOY_LONG_MAP=1" [F]="0ccfad3329b7 $E1B TOY_VPOINT=1" [G]="b3ece7eaa825 $E1B TOY_BURRRN=1"
 [H]="b945d92b2d6a $E1B TOY_V8J=1" [I]="3a739b73687d $E1B TOY_F3_TAILS=1" [C]="03257f9f6577 $E1B TOY_LAKE13=1"
 [J]="f9f17ea86b5e $E1B TOY_AIRFORCE=1" [L]="c40c5bbee67a $E1B TOY_REDLINE=1"
 [V]="eefb4ae97ab7 $E1B TOY_EXIT_J=1 TOY_R3_ROWS=1 TOY_VIVA_START=1"
 [M]="914a28b493c2 $E1B TOY_EXIT_J=1 TOY_R3_ROWS=1 TOY_SG2=1"
 [V2]="639839a7adba $E1B TOY_EXIT_J=1 TOY_R3_ROWS=1 TOY_VIVA_START=1 TOY_VIVA_STACK=1"
 [S]="08d46058a9ed $E1B TOY_EXIT_J=1 TOY_R3_ROWS=1 TOY_SPACE_RACE_FIT=1"
)
NAMES=${@:-std exp cart D F G H I C J L V M V2 S}
for K in $NAMES; do
  set -- ${X[$K]}; REV=$1; shift
  B=build/v$RUN-$K
  make -f Makefile.vmu-native-toy-suite-sci3-test $BASE "$@" BUILD_ID=$REV BUILD=$B KUI_SCI3=1 KUI_CDDA_RUN=$RUN $B/retail-toy-test-105.kui > /home/user/logs/v$RUN-$K.log 2>&1
  rc=$?
  why=$(grep -h "overlaps\|will not fit\|error:\|undefined reference\|\*\*\* \[" /home/user/logs/v$RUN-$K.log | grep -v Werror | head -2 | cut -c1-220 | tr '\n' ' ')
  echo "$K rc=$rc $why"
done
