#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# This builds only the host executable and the FatFs test formatter.
set -eu
export ASAN_OPTIONS=detect_leaks=0
S="$1"
OUT="$2"
F="$S/.deps/fatfs/source"
D="$(cd "$(dirname "$0")" && pwd)"
cd "$OUT"
opts=(-std=c11 -Wall -Wextra -Werror -O1 -g -fno-pie -no-pie -ffunction-sections -fdata-sections -fsanitize=address,undefined -fno-sanitize-recover=all -Wl,--gc-sections -I"$S/include" -I"$F" -I"$S/src/dreamcast" -I"$S/third_party/miniz" -DMINIZ_NO_ARCHIVE_APIS -DMINIZ_NO_STDIO -DMINIZ_NO_TIME -DMINIZ_NO_ZLIB_APIS -DMINIZ_NO_MALLOC)
sed 's/FF_USE_MKFS 0/FF_USE_MKFS 1/' "$S/config/ffconf.h" >format.h
cc "${opts[@]}" -include format.h "$S/tests/format_fatfs_fixture.c" "$F"/{ff,ffunicode}.c -o format
for kind in fat32 exfat; do ./format "$kind" "$kind.img"; done
cc "${opts[@]}" -w -c "$S/third_party/miniz/miniz.c" -o miniz.o
cc "${opts[@]}" "$D/test.c" "$S"/src/core/{boot_volume,boot_image,storage_probe,update,update_boot,update_file,update_handoff,runtime_image,runtime_file,runtime_module_bundle,storage_policy,hash,data,diskio}.c "$F"/{ff,ffunicode}.c miniz.o -o test
