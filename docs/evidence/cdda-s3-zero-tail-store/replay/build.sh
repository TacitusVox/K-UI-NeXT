#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
set -eu -o pipefail
W=$(pwd)
R=$(realpath "$1")
for row in base:72ae7bfa1f480adbb43ae0e722de3b50f6c78e9a s3:ef116912ef6322d043acab088efb50e38d935f90; do
  (
    tree=${row%:*}
    mkdir -p "$tree"
    git -C "$R" archive "${row#*:}" -- src include tests docs/evidence/kui-launch-prep-speed/{kspeed_route.c,kspeed_route.sh} docs/evidence/cdda-s3-zero-tail-store-spec/make_fixture.py |tar x -C "$tree"
    cd "$tree"
    k=docs/evidence/kui-launch-prep-speed
    python3 -I docs/evidence/cdda-s3-zero-tail-store-spec/make_fixture.py tests/test_games_native_cache.c test_games_native_cache.c
    # Include every requested path even if the S3 candidate asks for 17.
    sed 's/i<io.gmcache_stats \&\& i<16u/i<io.gmcache_stats \&\& i<sizeof(io.gmcache)\/sizeof(io.gmcache[0])/; /struct kui_sha256 names;/i\    if(io.gmcache_stats>sizeof(io.gmcache)/sizeof(io.gmcache[0])) abort();
    ' "$k/kspeed_route.c" > route.c
    EXTRA_DEF="-DKUI_NATIVE_SCAN_INDEX=1 -DKUI_NATIVE_GMCACHE_LIST=1"
    if [[ "$tree" = s3 ]]; then EXTRA_DEF+=" -DKUI_NATIVE_ZERO_TAIL_STORE=1"; fi
    source <(grep -E '^(SRC|DEF)=' "$k/kspeed_route.sh")
    echo "$tree $DEF" > flags.txt
    if [[ -n "${PACKAGED:-}" ]]; then python3 -I "$W/../packaged.py" route.c; fi
    cc -std=c11 -O2 -ffunction-sections -fdata-sections -Wl,--gc-sections -fno-pie -no-pie -Wl,--wrap=kui_sha256_update -Wl,--wrap=kui_native_scan_index_detach $DEF -Iinclude -I. -Itests route.c $SRC src/core/native_scan_index.c src/core/hash.c src/core/data.c -o route
  ) &
  pids+=($!)
done
for p in "${pids[@]}"; do wait "$p"; done
