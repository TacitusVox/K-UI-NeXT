#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The built programs of boot disc 5, the test takeover file and any real
# K-UI files named on the command line, through the loader's checks (host
# only). Run after `make -f config/boot5.mk boot5`.
#     sh tests/run_boot5_files.sh [a real K-UI program file ...]
set -eu
cd "$(dirname "$0")/.."
build=$(mktemp -d "${TMPDIR:-/tmp}/kui-boot5-files.XXXXXXXX")
trap 'rm -rf "$build"' EXIT
export UBSAN_OPTIONS=${UBSAN_OPTIONS:-halt_on_error=1}
fat=.deps/fatfs/source
[ -d "$fat" ] || fat=fatfs/source
${CC:-cc} -std=c11 -O1 -g -Wall -Wextra -Werror -Wpedantic -fsanitize=address,undefined \
    -ffunction-sections -fdata-sections -Wl,--gc-sections -Iinclude -I"$fat" -Isrc/bootdisc \
    tests/test_boot5_files.c src/bootdisc/check.c src/bootdisc/load.c src/bootdisc/pack.c src/core/boot_image.c \
    src/core/boot_volume.c src/core/storage_policy.c src/core/runtime_image.c src/core/data.c \
    src/core/diskio.c "$fat/ff.c" "$fat/ffunicode.c" -o "$build/files"
disc=build/boot5/disc5/program.kui
tools=build/boot5/tools5/program.kui
python3 -B tools/make_bootdisc_test.py "$disc" "$build/bootdisc-test.kui" >/dev/null
check() { "$build/files" "$@"; }
# Each program in its own place, and refused in every other.
check "$disc" disc OK
check "$disc" kui "a boot program"
check "$disc" tools "wrong kind of program"
check "$tools" tools OK
check "$tools" kui "a boot program"
check "$tools" disc "wrong kind of program"
# The test takeover file: 4.2 MiB, above version 4's limit, a disc program.
check "$build/bootdisc-test.kui" disc OK
[ "$(wc -c <"$build/bootdisc-test.kui")" -gt 4194368 ]
# Today's Card tools carries no origin record: the new disc program does
# not start it as its tools, and says so.
check resources/distribution/tools.kui tools "wrong kind of program"
for kui in "$@"; do
    check "$kui" kui OK
    check "$kui" disc "wrong kind of program"
done
echo "PASS boot disc 5 real files: both programs, the test takeover file, today's Card tools and $# K-UI file(s)"
