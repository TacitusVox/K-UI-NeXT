#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Monaco music study: a short disassembly excerpt of a startup program,
# START to STOP (hex, P1 addresses), with the host's SH-4 objdump.
# usage: excerpt.sh PROGRAM START STOP
set -e
P=$1; A=$2; B=$3
sh4-linux-gnu-objdump -D -b binary -m sh4 -EL --adjust-vma=0x8c010000 \
  --start-address=0x$A --stop-address=0x$B "$P" | sed -n '/^ *8c/p' | cut -f1,3-
