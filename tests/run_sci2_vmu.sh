#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Real VMU manager, storage worker sessions, FatFs and disposable card images.
set -eu
cd "$(dirname "$0")/.."
build=$(mktemp -d "${TMPDIR:-/tmp}/kui-sci2-vmu.XXXXXXXX")
trap 'rm -rf "$build"' EXIT
export ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0}
export UBSAN_OPTIONS=${UBSAN_OPTIONS:-halt_on_error=1}
make -s -f Makefile -f - VMU_TMP="$build" sci2-vmu-fixture <<'MAKE'
.PHONY: sci2-vmu-fixture
sci2-vmu-fixture:
	sed 's/^#define FF_USE_MKFS 0$$/#define FF_USE_MKFS 1/' config/ffconf.h > "$(VMU_TMP)/formatter.h"
	$(CC) $(HOST_FLAGS) $(SANITIZERS) -fno-pie -no-pie $(INCLUDES) \
	    -include "$(VMU_TMP)/formatter.h" tests/format_fatfs_fixture.c $(FATFS) -o "$(VMU_TMP)/format"
	$(CC) $(HOST_FLAGS) $(SANITIZERS) -fno-pie -no-pie -ffunction-sections -fdata-sections \
	    -DKUI_SCI2_STORAGE_GUI=1 -DKUI_SCI2_NATIVE_GUI=1 -DKUI_SCI2_RIPPER=1 \
	    -DKUI_VMU_CAPTURE_TEST_WRAP_CRC=1 $(INCLUDES) -Itests/vmu_stubs -Isrc/dreamcast -Isrc/loader \
	    $(CORE) $(DESTINATION) src/core/storage_probe.c $(FATFS) $(VMU_MANAGEMENT) \
	    src/core/hash.c src/apps/vmu.c src/dreamcast/storage_session.c src/dreamcast/sci2_gate.c \
	    src/dreamcast/sci2_native.c tests/test_sci2_vmu.c \
	    -Wl,--gc-sections,--wrap=kui_crc32,--wrap=kui_vmu_image_pack \
	    -Wl,--wrap=vmu_block_write,--wrap=vmufs_fat_write,--wrap=vmufs_dir_write -o "$(VMU_TMP)/vmu"
MAKE

run_vmu() {
    if ! "$build/vmu" "$build/$1.img" "$2" > "$build/last.log"; then
        cat "$build/last.log" >&2
        echo "Failed $kind SCI2 VMU $2" >&2
        exit 1
    fi
    echo "PASS $kind SCI2 VMU $2"
}
for kind in fat32 exfat; do
    "$build/format" "$kind" "$build/base.img"
    run_vmu base seed
    cp "$build/base.img" "$build/saved.img"
    run_vmu saved backup
    # A new process must rediscover the backup without any cached app state.
    for action in restore restore-swap restore-release restore-write-swap restore-sd-sync-fail; do
        cp "$build/saved.img" "$build/card.img"
        run_vmu card "$action"
    done
    for action in image-swap copy-ok delete-restore delete-remove delete-full delete-release delete-swap \
                  delete-sample delete-sd-write-fail delete-sd-sync-fail delete-readback-corrupt \
                  delete-final-sd-payload delete-cancel-backup bulk-ok bulk-release \
                  bulk-release-after-one bulk-swap-after-one bulk-cancel-after-one; do
        cp "$build/base.img" "$build/card.img"
        run_vmu card "$action"
    done
    rm -f "$build/base.img" "$build/saved.img" "$build/card.img"
done
