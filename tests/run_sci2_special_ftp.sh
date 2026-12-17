#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
cd "$(dirname "$0")/.."
make -s -f Makefile -f - build/browser-native-image <<'MAKE'
.PHONY: build/browser-native-image
build/browser-native-image: .deps/fatfs/source/ff.h
	@mkdir -p $(@D)
	$(CC) $(HOST_FLAGS) $(SANITIZERS) -fno-pie -no-pie $(INCLUDES) -Isrc/dreamcast -Ifirmware/kui-wifi/main -Itests \
		-DKUI_SCI2_NETWORK_GUI=1 -DKUI_SCI2_FTP=1 -DKUI_SCI2_SPECIAL_GUI=1 -DKUI_SCI2_STORAGE_GUI=1 -DKUI_SCI2_NATIVE_GUI=1 \
		$(FTP) $(CORE) $(FATFS) src/dreamcast/storage_session.c src/dreamcast/sci2_native.c \
		tests/w5500_model.c $(WIFI_MODEL) tests/browser_image.c $(FTP_WRAP) -o $@
MAKE
KUI_BROWSER_TEST_BINARY=build/browser-native-image UBSAN_OPTIONS=halt_on_error=1 python3 -B tests/test_browser_images.py
