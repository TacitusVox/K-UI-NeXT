#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Run from the root of the R3 branch in a full K-UI clone.
set -eu
base=58a04960e5a9cbd572cd660c7f8ce1cb54d1a6c0
evidence=docs/evidence/cdda-ab-r3
git cat-file -e "$base^{commit}"
(cd "$evidence" && sha256sum -c --quiet SHA256SUMS)
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
export GIT_INDEX_FILE="$tmp/index"
while read -r expected part
do
    git read-tree "$base"
    git apply --cached --whitespace=nowarn "$evidence/patches/$part.patch"
    actual=$(git write-tree)
    if [ "$actual" != "$expected" ]; then
        echo "$part tree mismatch. Expected $expected, got $actual" >&2
        exit 1
    fi
    printf '%s  %s\n' "$actual" "$part"
done < "$evidence/patches/trees.txt"
