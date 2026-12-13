#!/bin/bash
# Early SDK round 1: the three reader builds of this round, from a clean worktree at the reader commit or later
# (REPO, default /home/user/K-UI-NeXT). The recipe is the stream-ports round's, TOY_EARLY_SDK the one change.
#   new:  label 2e92c839c1aa, TOY_EARLY_SDK=1          (the round's reader)
#   ctl:  label 2e92c839c1aa, switch off               (the same label without the switch)
#   off:  label 87b0cf7e4123, switch off               (must equal 87b0cf7e4123's delivered bytes, 971504bf...)
# usage: build.sh [new|ctl|off ...]
R=${REPO:-/home/user/K-UI-NeXT}
P=/home/user/K-UI-NeXT/docs/evidence/cdda-stream-ports-round-1/build.sh
for b in "${@:-new ctl off}"; do
  for one in $b; do
    case $one in
      new) REPO=$R bash $P build/esdk-new 2e92c839c1aa TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 ;;
      ctl) REPO=$R bash $P build/esdk-ctl 2e92c839c1aa TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 ;;
      off) REPO=$R bash $P build/esdk-off 87b0cf7e4123 TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 ;;
      *) echo "unknown build $one" >&2; exit 2 ;;
    esac || exit 1
  done
done
sha256sum $R/build/esdk-*/retail-toy-test-105.kui
