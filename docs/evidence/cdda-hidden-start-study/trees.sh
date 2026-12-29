#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Two plain copies of commit 8f2bfe5d (the installed K-UI's branch): SCRATCH/base as it is, SCRATCH/rows with this
# study's three patches. Of docs/ only the three evidence folders the checks use are copied. Nothing in REPO changes.
# usage: trees.sh REPO SCRATCH   (REPO needs .deps; about 270 MB)
set -e
H=$(cd "$(dirname "$0")" && pwd); R=$(cd "${1:?usage: trees.sh REPO SCRATCH}" && pwd); S=${2:?usage: trees.sh REPO SCRATCH}
for t in base rows; do
  mkdir -p "$S/$t"; git -C "$R" archive 8f2bfe5d -- . ':(exclude)docs' | tar -x -C "$S/$t"
  git -C "$R" archive 8f2bfe5d docs/evidence/cdda-b2-seven-games-study docs/evidence/cdda-edc-study-2026-12-05 \
    docs/evidence/cdda-run-fix/recipes | tar -x -C "$S/$t"
  ln -sfn "$(readlink -f "$R/.deps")" "$S/$t/.deps"
done
for p in restart-callers fit-row kui-rows; do patch -s -p1 -d "$S/rows" < "$H/$p.patch"; done
echo "base: 8f2bfe5d; rows: 8f2bfe5d with restart-callers.patch, fit-row.patch and kui-rows.patch"
