#!/bin/bash
# Room round 2 (measurement aid): the worker's config and its members' sizes, compiled
# with exactly the flags of the build's own vmu_native_passive.o line (taken from the build log).
# usage: config_sizes.sh TREE BUILD_LOG OUT_DIR   (run with sh-elf-gcc on PATH)
set -e
T=${1:?tree}; LOG=${2:?build log}; O=${3:?out dir}; H=$(cd "$(dirname "$0")" && pwd)
L=$(grep -m1 -- "-o build/[^ ]*/native/src/loader/vmu_native_passive.o" "$LOG")
L=${L/-c src\/loader\/vmu_native_passive.c/-c $H/config_sizes.c}
L=$(echo "$L" | sed -E "s#-o build/[^ ]*/native/src/loader/vmu_native_passive.o#-o $O/config_sizes.o#")
mkdir -p "$O"; (cd "$T" && eval "$L")
python3 "$H/readconst.py" "$O/config_sizes.o" | grep -v '^\['
