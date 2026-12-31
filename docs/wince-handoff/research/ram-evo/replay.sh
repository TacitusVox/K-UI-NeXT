#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Run only with a new, private output folder and local game media.
set -euo pipefail
umask 077
ulimit -c 0
: "${EVO:?Evo CHD}" "${FLY_SRC:?Flycast tree}" "${FLY_BUILD:?Stock Flycast core build}" "${QVU1:?directory with chd_reader.py}"
D=$(dirname "$(realpath "$0")")
mkdir "${1:?new private output folder}"
cd "$1"
cp "$D/input.pad" .
export PYTHONDONTWRITEBYTECODE=1 PYTHONPATH="$QVU1" LP_NUM_THREADS=1 KEEP_RAM=1 OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1 KUI_REAL_TICK=1
unset KUI_TRACE QVU_APPLY CHECK_VIDEO STOP_AFTER_FRAME reicast_device_port1_slot1 reicast_device_port1_slot2
cc -O2 -I "$FLY_SRC/core/deps/libretro-common/include" "$D/host.c" "$FLY_BUILD/flycast_libretro.so" -l:libEGL.so.1 -l:libGL.so.1 -lpthread -lz -lm -ldl -o host
export LD_LIBRARY_PATH="$FLY_BUILD" HOME=$PWD XDG_CACHE_HOME=$PWD/cache TMPDIR=$PWD
./host "$EVO" 6000 evo 60 input.pad >log 2>&1
python3 -B "$D/summarize.py" >summary.json
python3 -B "$D/stereo.py" >stereo.json
