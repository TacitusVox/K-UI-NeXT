# SPDX-License-Identifier: GPL-3.0-only
KUI_SCI2_NETWORK_GUI ?= 1
ifneq ($(filter 0 1,$(KUI_SCI2_NETWORK_GUI)),$(KUI_SCI2_NETWORK_GUI))
$(error KUI_SCI2_NETWORK_GUI must be 0 or 1)
endif
SCI2_SCAN_CALLERS := build/dc/main-runtime.o build/dc/src/apps/ftp_server.o \
    build/dc/src/apps/games_storage.o build/dc/src/apps/games_media.o build/dc/src/apps/games_covers.o
.PHONY: force-gui-scan-config
force-gui-scan-config:
build/dc/sci2-gui-scan.config: force-gui-scan-config
	@mkdir -p $(@D)
	@printf '%s\n' '$(KUI_SCI2_RIPPER) $(KUI_SCI2_NETWORK_GUI)' > $@.new
	@cmp -s $@.new $@ && rm $@.new || mv $@.new $@
$(SCI2_SCAN_CALLERS): build/dc/sci2-gui-scan.config config/gui-scan-storage.mk
ifeq ($(KUI_SCI2_RIPPER)$(KUI_SCI2_NETWORK_GUI),11)
$(SCI2_SCAN_CALLERS): CPPFLAGS += -DKUI_SCI2_NETWORK_GUI=1
endif

# Keep the resident GUI within its existing memory map. Restrict size
# optimization to the download client, media jobs and report machinery.
MEDIA_SCAN_JOBS := build/dc/src/apps/media_download.o build/dc/src/core/internet_http.o \
    build/dc/src/apps/games_media.o build/dc/src/apps/media_scan_report.o
$(MEDIA_SCAN_JOBS): CPPFLAGS += -Os
# The report header includes the same revision as the GUI banner.
build/dc/src/apps/media_scan_report.o: force-build-id
$(MEDIA_SCAN_JOBS): config/gui-scan-storage.mk

# Official builds use a header derived from the reviewed distribution module.
# Developers can still relink their own module or omit H.264 entirely.
KUI_AVC_PREVIEWS ?= 0
KUI_AVC_PIN_DIR ?=
ifneq ($(filter 0 1,$(KUI_AVC_PREVIEWS)),$(KUI_AVC_PREVIEWS))
$(error KUI_AVC_PREVIEWS must be 0 or 1)
endif
build/dc/avc-preview.config: force-gui-scan-config
	@mkdir -p $(@D)
	@printf '%s\n' '$(KUI_AVC_PREVIEWS)' '$(subst ','"'"',$(KUI_AVC_PIN_DIR))' > $@.new
	@cmp -s $@.new $@ && rm $@.new || mv $@.new $@
AVC_WORKER_OBJECTS := build/dc/src/apps/media_download.o build/dc/src/core/bench.o build/dc/src/core/storage_test.o
$(AVC_WORKER_OBJECTS): build/dc/avc-preview.config config/gui-scan-storage.mk
ifeq ($(KUI_AVC_PREVIEWS),1)
$(AVC_WORKER_OBJECTS): CPPFLAGS += -DKUI_AVC_PREVIEWS=1
ifneq ($(strip $(KUI_AVC_PIN_DIR)),)
build/dc/src/apps/media_download.o: CPPFLAGS += -I$(KUI_AVC_PIN_DIR)
build/dc/src/apps/media_download.o: $(KUI_AVC_PIN_DIR)/avc_verified.h
else
build/dc/src/apps/media_download.o: CPPFLAGS += -Ibuild/avc
build/dc/src/apps/media_download.o: build/avc/avc_verified.h
build/avc/preview.kav build/avc/avc_verified.h &: tools/link_avc_module.py tools/pack_avc_pages.c \
        config/media-avc/catalog.json tools/index_avc_packets.py tools/build_avc_libs.sh $(wildcard src/preview_avc/*.c src/preview_avc/*.h src/preview_avc/*.ld config/media-avc/*.patch)
	bash tools/build_avc_libs.sh sh4
	python3 tools/link_avc_module.py .deps/avcodec6 build/avc
endif
endif

# Only the SD GUI opts in. Its bench adapter is a separate object because
# the diagnostic CD links the original adapter from the same source file.
# 0 restores the 4C special paths and the original SCI diagnostic probes.
KUI_SCI2_SPECIAL_GUI ?= 1
ifneq ($(filter 0 1,$(KUI_SCI2_SPECIAL_GUI)),$(KUI_SCI2_SPECIAL_GUI))
$(error KUI_SCI2_SPECIAL_GUI must be 0 or 1)
endif
KUI_SCI2_NATIVE_GUI ?= 1
ifneq ($(filter 0 1,$(KUI_SCI2_NATIVE_GUI)),$(KUI_SCI2_NATIVE_GUI))
$(error KUI_SCI2_NATIVE_GUI must be 0 or 1)
endif
KUI_SCI2_STORAGE_GUI ?= 1
ifneq ($(filter 0 1,$(KUI_SCI2_STORAGE_GUI)),$(KUI_SCI2_STORAGE_GUI))
$(error KUI_SCI2_STORAGE_GUI must be 0 or 1)
endif
SPECIAL_GUI_CALLERS := build/dc/src/apps/ftp_server.o build/dc/src/apps/games_media.o \
    build/dc/src/dreamcast/sci2_trial.o
$(SPECIAL_GUI_CALLERS): build/dc/sci2-storage.config config/gui-scan-storage.mk
STORAGE_GUI_CALLERS := build/dc/sci2-core/capture.o \
    build/dc/src/dreamcast/capture.o build/dc/src/dreamcast/media_view.o \
    $(addprefix build/dc/src/apps/,files.o files_picture.o music.o music_player.o maintenance_platform.o \
        disc_region.o disc_vmu_launcher.o games_covers.o wifi_update.o \
        vmu.o vmu_import.o games_storage.o media_scan_report.o disc_cards.o vmu_history.o vmu_game_info.o vmu_wizard.o) \
    build/dc/main-runtime.o build/dc/src/dreamcast/storage_session.o \
    build/dc/src/dreamcast/sci2_gate.o build/dc/src/dreamcast/sci2_session.o
build/dc/sci2-storage.config: force-gui-scan-config
	@mkdir -p $(@D)
	@printf '%s\n' '$(KUI_SCI2_RIPPER) $(KUI_SCI2_STORAGE_GUI) $(KUI_SCI2_NATIVE_GUI) $(KUI_SCI2_SPECIAL_GUI) $(KUI_SCI2_NETWORK_GUI)' > $@.new
	@cmp -s $@.new $@ && rm $@.new || mv $@.new $@
ifeq ($(KUI_SCI2_RIPPER)$(KUI_SCI2_STORAGE_GUI),11)
RUNTIME_OBJECTS += build/dc/src/dreamcast/storage_session.o build/dc/src/dreamcast/sci2_check.o
# Audit only the SD GUI's legacy adapter. Leave the CD, standalone tools,
# comparison builds and freestanding reader inputs on their original objects.
RUNTIME_OBJECTS := $(subst build/dc/sd-runtime.o,build/dc/src/dreamcast/sd_gui.o,$(RUNTIME_OBJECTS))
STORAGE_GUI_CALLERS += build/dc/src/dreamcast/sd_gui.o build/dc/src/dreamcast/sci2_check.o
build/dc/src/dreamcast/sd_gui.o: CPPFLAGS += -DKUI_VMU_GAME_CARDS=1
ifneq ($(KUI_SCI2_NATIVE_GUI)$(KUI_SCI2_SPECIAL_GUI)$(KUI_SCI2_NETWORK_GUI),111)
build/dc/src/dreamcast/sd_gui.o: CPPFLAGS += -DKUI_SCI_ASYNC_RUNTIME=1
endif
build/dc/src/dreamcast/sd_gui.o build/dc/src/dreamcast/sci2_check.o: CPPFLAGS += -DKUI_SCI2_RIPPER=1
build/dc/src/dreamcast/sci2_check.o: CPPFLAGS += -Os
RUNTIME_OBJECTS := $(subst build/dc/src/dreamcast/bench.o,build/dc/bench-runtime.o,$(RUNTIME_OBJECTS))
STORAGE_GUI_CALLERS += build/dc/bench-runtime.o
build/dc/bench-runtime.o: src/dreamcast/bench.c
	@mkdir -p $(@D)
	kos-cc -std=c11 -Wall -Wextra -Werror -MMD -MP $(CPPFLAGS) -c $< -o $@
ifeq ($(KUI_SCI2_NATIVE_GUI),1)
RUNTIME_OBJECTS += build/dc/src/dreamcast/sci2_native.o
STORAGE_GUI_CALLERS += build/dc/src/dreamcast/sci2_native.o
build/dc/src/dreamcast/sci2_native.o: CPPFLAGS += -DKUI_SCI2_RIPPER=1 -Os
ifeq ($(KUI_SCI2_SPECIAL_GUI)$(KUI_SCI2_NETWORK_GUI),11)
STORAGE_GUI_CALLERS += $(SPECIAL_GUI_CALLERS)
$(STORAGE_GUI_CALLERS): CPPFLAGS += -DKUI_SCI2_SPECIAL_GUI=1
RUNTIME_OBJECTS := $(filter-out build/dc/src/dreamcast/sci_async_probe.o build/dc/src/dreamcast/sci_async_heartbeat.o,$(RUNTIME_OBJECTS))
endif
$(STORAGE_GUI_CALLERS): CPPFLAGS += -DKUI_SCI2_NATIVE_GUI=1
endif
$(STORAGE_GUI_CALLERS): CPPFLAGS += -DKUI_SCI2_STORAGE_GUI=1
endif
$(STORAGE_GUI_CALLERS): build/dc/sci2-storage.config config/gui-scan-storage.mk
