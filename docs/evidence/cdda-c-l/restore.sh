#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Reassemble and check the archived handoff, without changing a Git checkout.
set -eu
here=$(CDPATH='' cd -P "$(dirname "$0")" && pwd)
name=KUI-CDDA-C-L-Claude-Handoff-16DEC2026.zip
if [ "$#" -gt 1 ]; then
    echo "Usage: sh restore.sh [new-directory]" >&2
    exit 2
fi
if [ "$#" -eq 1 ]; then
    mkdir -- "$1"
    dest=$(CDPATH='' cd -P "$1" && pwd)
else
    dest=$(mktemp -d "${TMPDIR:-/tmp}/kui-cdda-cl.XXXXXXXX")
    dest=$(CDPATH='' cd -P "$dest" && pwd)
fi
printf 'Handoff directory: %s\n' "$dest"
(
    cd "$here/archive"
    sha256sum -c --quiet parts.sha256
    while read -r hash part
    do
        cat "$part"
    done < parts.sha256
) > "$dest/$name"
cd "$dest"
sha256sum -c "$here/handoff.sha256"
unzip -q "$name"
sha256sum -c --quiet SHA256SUMS
(cd Source && sha256sum -c --quiet SHA256SUMS.txt)
mkdir originals
tar -xJf C-L-originals.tar.xz -C originals
(cd originals && sha256sum -c ../ORIGINAL-ZIPS.sha256)
cmp Source/KUI-CDDA.bundle "$here/Source/KUI-CDDA.bundle"
printf 'All ten original ZIPs verified in %s/originals\n' "$dest"
