#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Supply absolute paths for each input. See README.md.
set -eo pipefail
if [[ $# -ne 10 ]]; then
  echo "Use: bash replay.sh AB_GUI A2_GUI B2_GUI A_INPUTS B_INPUTS OLD_KITS R2_KITS OTHER_MENUS A3_MODULE COMBINED_ZIP" >&2
  exit 2
fi
here=$(cd "$(dirname "$0")" && pwd)
AB=$1 A=$2 B=$3
shift 3
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT
export ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 CHECK_PRESSURE=1
unset QUICK WARM COOKED HEAP_BUDGET CANCEL_ON_EXEC
for label in combined Apressure Bpressure; do
    case "$label" in combined) tree=$AB; group=A;; Apressure) tree=$A; group=A;; Bpressure) tree=$B; group=B;; esac
    (cd "$tree"; source .deps/kos/environ.sh; python3 -B "$here/build.py" "$group" "$scratch/build-$label")
done
check=(python3 -B "$here/check.py" "$AB" "$1" "$2" "$3" "$4" "$5" "$scratch" "$6" "$7")
"${check[@]}"
QUICK=1 WARM=1 "${check[@]}"
QUICK=1 COOKED=1 "${check[@]}"

# Optional private scratch output for the linked stage checks. An empty
# directory is required. Do not include these generated records in reports.
if [[ -n ${PRIVATE_RECORDS_DIR:-} ]]; then
    mkdir "$PRIVATE_RECORDS_DIR"
    cp "$scratch/private-records/"*.bin "$PRIVATE_RECORDS_DIR/"
fi
