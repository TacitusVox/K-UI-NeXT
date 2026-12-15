#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# K-UI launch-preparation speed-up, after the merge of the line check_gui_lines.py named: each K-UI rebuilt from a
# clean build/ in its clean worktree (tools/build_distribution_gui.sh --candidate, then tools/runtime_package.py with
# the commit's 12-digit ID), boot.kui a copy of runtime.kui.
# usage: SCRATCH=<dir> rebuild.sh WORKTREE LOGNAME
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
cd ${1:?} || exit 1; L=${SCRATCH:?}/logs; export TMPDIR=$SCRATCH/tmp; mkdir -p $TMPDIR
B=$(git rev-parse HEAD | cut -c1-12)
echo "$2: commit $(git rev-parse HEAD); worktree changes: $(git status --porcelain --untracked-files=no | wc -l)"
D=build; rm -rf "${PWD:?}/${D:?}"; rm -f runtime.kui boot.kui
bash tools/build_distribution_gui.sh --candidate > $L/$2-build.log 2>&1 || { echo "build FAIL"; exit 1; }
python3 tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id $B > $L/$2-package.log 2>&1 || { echo "package FAIL"; exit 1; }
cp runtime.kui boot.kui; cmp runtime.kui boot.kui && echo "boot.kui = runtime.kui"
python3 tools/runtime_package.py verify runtime.kui
sha256sum runtime.kui; ls -l runtime.kui
