#!/bin/bash
# The test recipe's mechanism, shown with make -n (nothing is compiled). In the scratch tree WT,
# for the standard CD music reader's recorded switches (build_readers.sh line 8 and 13, through
# cdda-stream-ports-round-1/build.sh), print the commands of:
#   delivered  Makefile.vmu-native-toy-suite
#   test0      the draft test recipe with KUI_SCI3=0
#   test1      the draft test recipe with KUI_SCI3=1
#   trapA      test1 without "override" on RESIDENT_SRC: the recipe's after-check stops make
#   trapB      test1 without the Legacy list fixed: the recipe's after-check stops make
#   trapA0     trapA without the after-checks (RECIPEDIR/unchecked): passes, keeps the New link's bus
#   trapB0     trapB without the after-checks: passes, drops the Legacy link's bus
# and diff each against delivered. usage: recipe_check.sh WT RECIPEDIR OUTDIR
SD=$(dirname "$(readlink -f "$0")"); WT=$(readlink -f "$1"); RD=$(readlink -f "$2"); O=$(mkdir -p "$3" && readlink -f "$3")
cd "$WT" || exit 1
source .deps/kos/environ.sh >/dev/null 2>&1
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH PYTHONDONTWRITEBYTECODE=1
unset MAKEFLAGS
E1B="TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1 TOY_ZERO_TAIL_CACHED=1 TOY_ROUTE_BIND_CACHED=1 TOY_EARLY_P2_FORM3=1"
EXTRA="TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1"
B=build/mk-std
args="$(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt) $EXTRA $E1B TOY_EXIT_J=1 TOY_R3_ROWS=1 BUILD_ID=78b9fec622e6 BUILD=$B $B/retail-toy-test-105.kui"
run() { make -n -f "$1" $args "${@:2}" > "$O/$NAME.txt" 2> "$O/$NAME.err"; echo "$NAME rc=$?" >> "$O/rc.txt"; }
: > "$O/rc.txt"
NAME=settle run Makefile.vmu-native-toy-suite
NAME=delivered run Makefile.vmu-native-toy-suite
NAME=test0 run "$RD/Makefile.vmu-native-toy-suite-sci3-test" KUI_SCI3=0
NAME=test1 run "$RD/Makefile.vmu-native-toy-suite-sci3-test" KUI_SCI3=1
NAME=trapA run "$RD/Makefile.trap-no-override" KUI_SCI3=1
NAME=trapB run "$RD/Makefile.trap-no-legacy-freeze" KUI_SCI3=1
NAME=trapA0 run "$RD/unchecked/Makefile.trap-no-override" KUI_SCI3=1
NAME=trapB0 run "$RD/unchecked/Makefile.trap-no-legacy-freeze" KUI_SCI3=1
for n in settle test0 test1 trapA trapB trapA0 trapB0; do
  if [ -s "$O/$n.err" ]; then echo "$n: stopped, $(cat "$O/$n.err")" >> "$O/rc.txt"; rm -f "$O/$n.txt"; continue; fi
  diff "$O/delivered.txt" "$O/$n.txt" > "$O/$n.diff"; echo "$n: $(grep -c '^[<>]' "$O/$n.diff") changed lines" >> "$O/rc.txt"
done
for n in test0 test1 trapA0 trapB0; do echo "=== $n against delivered"; python3 "$SD/token_diff.py" "$O/delivered.txt" "$O/$n.txt"; done > "$O/token-diff.txt"
cat "$O/rc.txt"
