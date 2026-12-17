#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# External save imports with SCI2 identity, geometry and release faults.
set -eu
cd "$(dirname "$0")/.."
export ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0}
export UBSAN_OPTIONS=${UBSAN_OPTIONS:-halt_on_error=1}
make -f Makefile -f - build/sci2-vmu-import-image <<'MAKE'
.PHONY: build/sci2-vmu-import-image
build/sci2-vmu-import-image: tests/vmu_import_image.c $(CORE) $(DESTINATION) src/core/storage_probe.c src/core/files_path.c src/core/hash.c src/core/crc16.c $(FATFS) $(VMU_MANAGEMENT) src/core/vmu_save_format.c src/apps/vmu_import.c src/apps/vmu.c
	@mkdir -p $(@D)
	$(CC) $(HOST_FLAGS) $(SANITIZERS) -fno-pie -no-pie $(INCLUDES) -Itests/vmu_stubs -Isrc/dreamcast \
	    -DKUI_SCI2_STORAGE_GUI=1 -DKUI_SCI2_NATIVE_GUI=1 $^ -Wl,--wrap=f_rename,--wrap=kui_media_volume -o $@
MAKE
PYTHONPATH=tests python3 -B - <<'PY'
import test_vmu_import_images as suite

suite.BINARY = str(suite.ROOT / "build/sci2-vmu-import-image")
suite.main(sci2=True)
PY
