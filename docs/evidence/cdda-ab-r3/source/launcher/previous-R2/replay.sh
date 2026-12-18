#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Use absolute paths for each argument. A0 means the first 4B-A menu checkout.
set -eo pipefail
here=$(cd "$(dirname "$0")" && pwd)
A0=$1
A=$2
B=$3
shift 3
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT
export ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1
for label in A0 A B Apressure Bpressure; do
    case "$label" in A0) tree=$A0;; A*) tree=$A;; B*) tree=$B;; esac
    case "$label" in *pressure) export CHECK_PRESSURE=1;; *) unset CHECK_PRESSURE;; esac
    (cd "$tree"; source .deps/kos/environ.sh; python3 -B "$here/build.py" "${label:0:1}" "$scratch/build-$label")
done
for trial in switch pressure; do
    python3 -B "$here/$trial.py" "$A" "$@" "$scratch"
done
