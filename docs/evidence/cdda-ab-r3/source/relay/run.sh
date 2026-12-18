#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Use the R3 reader checkouts and a directory of private record files.
set -eu
d=$(dirname "$(realpath "$0")")
A=$(realpath "$1")
B=$(realpath "$2")
C=$(realpath "$3")
inputsA=$(realpath "$4")
inputsB=$(realpath "$5")
records=$(realpath "$6")
uefa=$(realpath "$7")
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT
export PATH="$A/.deps/sh-elf/bin:$PATH"
git -C "$A" show HEAD:docs/evidence/cdda-f1-study-2026-12-11/emu.c >"$scratch/emu.c"
export d A B C inputsA inputsB records uefa scratch
function linked_cdda_case() {
    set -eu
    local id=$1 build source
    case "$id" in
      424|742)   build="$C/build/exp";source="$inputsA";;
      698|715)   build="$A/build/fix-1523735084fd";source="$inputsA";;
      1026|1370) build="$B/build/fix-65376f42d237";source="$inputsB";;
      *) exit 2;;
    esac
    mkdir "$scratch/$id"
    cd "$scratch/$id"
    ln -s "$records" records
    ln -s "$source/$id.bin" .
    ln -s "$source/$id.ip" .
    unset ZONE CABLE
    python3 -B "$d/relay.py" "$build" "$scratch/emu.c" "$id" >result
    cmp result "$d/relay-$id.txt"
    echo "PASS $id"
    if [[ "$id" = 1370 ]];then
        python3 -B "$d/volume.py" "$uefa"
        python3 -B "$d/extend.py" "$build" "$scratch/emu.c" "$id" >extended
        cmp extended "$d/uefa.log"
        echo "PASS UEFA extended"
    fi
}
export -f linked_cdda_case
printf '%s\n' 1370 424 742 715 698 1026 | xargs -P 3 -n 1 bash -c 'linked_cdda_case "$0"'
