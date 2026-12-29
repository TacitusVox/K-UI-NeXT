#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Does any of the 24 Windows CE recipes read a file that the reader commits of the study change? Asked before the
# commits exist, so the names are given by hand: ../cdda-yamazaki-build/wince_inputs.py (on the build line, not yet
# here), with this list in place of its git diff, in a scratch copy. Nothing is built: make -n and gcc -M only.
# About a minute and 60 MB of scratch. After the build, run wince_inputs.py itself on the real commits.
# usage: SOURCE=CHECKOUT wince.sh SCRATCH    (CHECKOUT: the build line with .deps, only read)
set -e
R=$(readlink -f "$SOURCE"); mkdir -p "$1"; S=$(readlink -f "$1"); T=$S/ce-tree
rm -rf "${T:?}"; mkdir -p "$T/docs/evidence/x"
( cd "$R"; git ls-files 'Makefile*' config include src tools tests fatfs third_party data \
    'docs/evidence/wince-cdda-*-kernels-*.json' | grep -v '\.kui$\|\.zip$\|\.bin$' | tar cf - -T - ) | tar xf - -C "$T"
for d in resources firmware hardware .deps; do ln -s "$R/$d" "$T/$d"; done
python3 -I - "$R/docs/evidence/cdda-yamazaki-build/wince_inputs.py" "$T/docs/evidence/x/wince_inputs.py" <<'P'
import re, sys
s = open(sys.argv[1]).read()
new, n = re.subn(r"changed = \{f for f in subprocess.*?\n.*?\}\n", "changed = set(sys.argv[1:])\n", s, count=1)
assert n == 1 and 'git' not in new.split('changed = ')[1].splitlines()[0]
open(sys.argv[2], 'w').write(new)
P
cd "$T"; source .deps/kos/environ.sh >/dev/null 2>&1 || true; export PATH=$R/.deps/sh-elf/bin:$PATH
nice python3 docs/evidence/x/wince_inputs.py src/loader/native_game_vga_stage.inc include/kui/native_direct_tail.h \
  include/kui/game_memory_fit_catalog.inc Makefile.vmu-native-toy-suite || true
cd "$S"; rm -rf "${T:?}"
