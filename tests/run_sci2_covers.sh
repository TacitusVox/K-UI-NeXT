#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# FatFs integration for the local box-art worker. Only the card gate is simulated.
set -eu
cd "$(dirname "$0")/.."
export ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0}
export UBSAN_OPTIONS=${UBSAN_OPTIONS:-halt_on_error=1}
make -f Makefile -f - build/sci2-covers-image <<'MAKE'
.PHONY: build/sci2-covers-image
build/sci2-covers-image: $(MEDIA_LIBRARY) $(CORE) $(FATFS) src/dreamcast/storage_session.c
	$(CC) $(HOST_FLAGS) $(SANITIZERS) $(INCLUDES) -Isrc/dreamcast -Isrc/apps \
	    -DKUI_SCI2_STORAGE_GUI=1 -DKUI_SCI2_NETWORK_GUI=1 -DKUI_SCI2_FTP=1 $^ tests/games_covers_image.c $(GAMES_COVERS_WRAP) -lm -o $@
MAKE
PYTHONPATH=tests python3 - <<'PY'
import test_games_covers_images as suite

suite.BINARY = str(suite.ROOT / "build/sci2-covers-image")
suite.CASES = ("sci2", "sci2-cancel", "local", "local-early-stop", "local-stop",
               "local-busy", "local-refused", "local-release")
suite.main()
PY
