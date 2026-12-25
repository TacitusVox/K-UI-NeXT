# SPDX-License-Identifier: GPL-3.0-only
# Optional integration suite, after building the SH-4 module and native libs.
AVC_DEPS ?= .deps/avcodec6
AVC_HOST := $(AVC_DEPS)/host
AVC_LIBS := $(AVC_HOST)/libavcodec/libavcodec.a $(AVC_HOST)/libavutil/libavutil.a
AVC_TEST_INPUTS := $(MEDIA_CLIENT_TEST) $(MEDIA_HEADERS) tests/test_media_download.c \
    src/core/bench.c src/core/crc16.c src/core/worker_scratch.h tests/avc_media_download.inc $(wildcard src/preview_avc/*) build/avc/avc_verified.h

build/test-avc-download: $(AVC_TEST_INPUTS) $(AVC_LIBS)
	$(CC) $(HOST_FLAGS) $(SANITIZERS) -ffunction-sections -fdata-sections $(INCLUDES) \
	    -DKUI_AVC_PREVIEWS=1 -DKUI_AVC_HOST_TEST=1 -DKUI_AVC_HOST_DECODE=1 \
	    -Isrc -Ibuild/avc -I$(AVC_HOST) -I$(AVC_DEPS)/ffmpeg-7.1.4 \
	    $(MEDIA_CLIENT_TEST) src/core/bench.c src/core/crc16.c tests/test_media_download.c src/preview_avc/decode.c \
	    $(AVC_LIBS) -Wl,--gc-sections,--wrap=malloc -lm -o $@

.PHONY: test-avc
test-avc: build/test-avc-download test-internet-extra
	test -n "$(AVC_FIXTURES)"
	$(CC) $(HOST_FLAGS) $(SANITIZERS) tests/test_avc_packets.c -o build/test-avc-packets
	./build/test-avc-packets
	python3 tests/test_avc_index.py
	python3 tests/test_avc_boot_ids.py
	python3 tools/index_avc_packets.py "$(AVC_FIXTURES)" --check
	python3 tests/avc_decode.py "$(AVC_DEPS)" "$(AVC_FIXTURES)"
	./build/test-avc-download build/avc/preview.kav "$(AVC_FIXTURES)/T2202M.mp4" "$(AVC_FIXTURES)"
