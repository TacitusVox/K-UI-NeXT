#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Usage: bash run.sh B_REPO PRIVATE_INPUT_DIR LINKED_BUILD_DIR [case ...]
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
here=$(dirname "$(realpath "$0")")
repo=$(realpath "$1")
private=$(realpath "$2")
linked=$(realpath "$3")
shift 3
if [ "$#" -eq 0 ]; then set -- 1026 1370 1066 425; fi
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
cd "$tmp"
mkdir records repeat
k=docs/evidence/kui-launch-prep-speed
p=docs/evidence/cdda-s3-zero-tail-store/replay
emu=docs/evidence/cdda-f1-study-2026-12-11/emu.c
git -C "$repo" archive "${SOURCE_REF:-HEAD}" -- src include tests "$k"/{kspeed_route.c,kspeed_route.sh} docs/evidence/cdda-s3-zero-tail-store-spec/make_fixture.py "$p"/{packaged,paths}.py "$emu" | tar x
python3 -I docs/evidence/cdda-s3-zero-tail-store-spec/make_fixture.py tests/test_games_native_cache.c test_games_native_cache.c
cp "$k/kspeed_route.c" route.c
python3 -I "$p/packaged.py" route.c
python3 -I "$here/observe.py"
EXTRA_DEF=""
source <(grep -E '^(SRC|DEF)=' "$k/kspeed_route.sh")
flags=$(cut -d' ' -f2- "$here/both.flags.txt")
cc -std=c11 -O2 -ffunction-sections -fdata-sections -Wl,--gc-sections -fno-pie -no-pie -Wl,--wrap=kui_sha256_update -Wl,--wrap=kui_native_scan_index_detach $flags -Iinclude -I. -Itests route.c $SRC src/core/native_scan_index.c src/core/hash.c src/core/data.c -o route
for k in "$@"; do
 case "$k" in 1026|1370|1066|425) ;; *) echo "Unknown game identifier" >&2; exit 1;; esac
 ln -s "$private/$k.bin" "$k.bin"
 ln -s "$private/$k.ip" "$k.ip"
 printf '%s\t%s.bin\n' "$k" "$k" >> games
done
module="$linked/retail-native-dual.kui"
revision=$(dd if="$module" bs=1 skip=40 count=12 status=none)
RECORDS="$PWD" ./route "$module" "$revision" < games > launches.jsonl
python3 -I "$here/replay.py" "$linked" "$emu" "$@"
