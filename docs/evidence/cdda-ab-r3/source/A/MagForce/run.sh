#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
set -eo pipefail
dir=$(dirname "$(realpath "$0")")
src=$(realpath "$1")
private=$(realpath "$2")
baseline=$(realpath "$3")
r2=$(realpath "$4")
r3=$(realpath "$5")
export PATH="$src/.deps/sh-elf/bin:$PATH" PYTHONPATH="$src/tests" PYTHONDONTWRITEBYTECODE=1
python3 -B "$src/tests/test_game_port_split.py" "$private/715.bin" "$private/715.ip" "$private/698.bin" "$private/698.ip"
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT
mkdir "$scratch/tests"
cp "$src/tests/"*.py "$scratch/tests"
ln -s "$src/tools" "$scratch/tools"
if ! grep -q 'if at in out:' "$scratch/tests/test_stage_hook_putback.py"; then
    (cd "$scratch"; patch -s -p1 < "$dir/literal-pool.patch")
fi
PYTHONPATH="$scratch/tests" python3 -B "$scratch/tests/test_stage_port_split.py" --build "$r3"
python3 -B "$dir/timing.py" "$private/698.bin" "$private/697.bin" "$baseline/native-worker.elf" "$r2/native-worker.elf" "$r3"
