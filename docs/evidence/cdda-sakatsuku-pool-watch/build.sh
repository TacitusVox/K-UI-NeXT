#!/bin/bash
# The pool-watch round's reader builds (docs/cdda-sakatsuku-pool-watch.md, checks 1-2), in a clean worktree at
# the pool-watch commit. The switch is on in the first build only.
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
S=/tmp/claude-0/-home-user-K-UI-NeXT/ab916df9-0d73-5544-8f98-7ed71687a0dd/scratchpad; R=$S/pw; L=$R/logs; mkdir -p $L
EV=/home/user/K-UI-NeXT/docs/evidence
C=$1; ID=$2
cd /home/user/K-UI-NeXT
[ -d $R/wt ] || git worktree add --detach $R/wt $C >/dev/null 2>&1; ln -sfn /home/user/K-UI-NeXT/.deps $R/wt/.deps
cd $R/wt; echo "worktree at $(git rev-parse HEAD)"
step() { name=$1; shift; "$@" > $L/$name.log 2>&1; rc=$?; [ $rc = 0 ] && echo "ok   $name" || echo "FAIL $name (exit $rc)"; }
B1="$(sed -n 1p $EV/cdda-sakatsuku-b1/recipe.txt | sed 's/ BUILD_ID=41d5b94ad737 BUILD=build\/b1-41d5b94ad737 build\/b1-41d5b94ad737\/retail-toy-test-105.kui$//')"
SW="$(cat $EV/cdda-edc-study-2026-12-05/switches.txt)"
CDDA="make -f Makefile.vmu-native-toy-suite $SW TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 BUILD_ID=b3fd7835b486"
step pool-watch bash -c "source .deps/kos/environ.sh; $B1 TOY_POOL_WATCH=1 BUILD_ID=$ID BUILD=build/pw-$ID build/pw-$ID/retail-toy-test-105.kui"
step b1-off bash -c "source .deps/kos/environ.sh; $B1 BUILD_ID=41d5b94ad737 BUILD=build/b1 build/b1/retail-toy-test-105.kui"
step cdda-off bash -c "source .deps/kos/environ.sh; $CDDA BUILD=build/cdda build/cdda/retail-toy-test-105.kui"
step dual-installed make -f Makefile.vmu-native-background-compact KUI_NATIVE_BACKGROUND_MAP160=0 BUILD_ID=f8807cb16561 BUILD=build/cmp-installed build/cmp-installed/retail-native-dual.kui
sha256sum build/pw-$ID/retail-toy-test-105.kui build/b1/retail-toy-test-105.kui build/cdda/retail-toy-test-105.kui build/cmp-installed/retail-native-dual.kui
