# SPDX-License-Identifier: GPL-3.0-only
# Boot disc version 5 (docs/boot-disc-plan.md): the disc program, which never
# writes to a card, and the tools program. config/sci2-bootstrap.mk and the
# programs it builds are left as they are.
include Makefile.dc
.DEFAULT_GOAL := boot5
.PHONY: boot5 boot5-disc boot5-tools boot5-test
# 4: the owner's four pictures, one chosen at each start. 1: one picture.
BOOT_PICTURES ?= 4
ifeq ($(filter 1 4,$(BOOT_PICTURES)),)
$(error BOOT_PICTURES must be 1 or 4)
endif
boot5_art := $(addprefix build/boot5/v5/,Lighthouse.inc CoastRoad.inc RedUmbrella.inc NightDesk.inc)
build/boot5/v5/%.inc: resources/branding/boot-v5/%.png tools/build_boot_v4.py tools/build_splash.py
	python3 -B tools/build_boot_v4.py $* $@
boot5: boot5-disc boot5-tools
# On the PC: the loader on FAT32 and exFAT images, the screens and their pictures.
boot5-test: $(boot5_art) build/boot_splash_art.inc
	sh tests/run_boot5_load.sh
	sh tests/run_boot5_folder.sh
	sh tests/run_boot5_ui.sh
	sh tests/run_boot_v4.sh 5
# Shared pictures are made before the two sub-makes start.
boot5-disc boot5-tools: $(boot5_art) build/boot_splash_art.inc
	$(MAKE) -f config/boot5.mk BOOT5_VARIANT=$(@:boot5-%=%)5 boot5-image

ifneq ($(BOOT5_VARIANT),)
ifeq ($(filter disc5 tools5,$(BOOT5_VARIANT)),)
$(error Invalid BOOT5_VARIANT)
endif
boot5_dir := build/boot5/$(BOOT5_VARIANT)
boot5_skip := src/dreamcast/sd.c src/loader/sd_reader.c src/loader/sci_sd_bus.c src/dreamcast/sci_sd_storage.c
# The new main program stands where the shared one stood in the link order.
boot5_sources := $(patsubst src/dreamcast/main.c,src/bootdisc/main.c,$(filter-out $(boot5_skip),$(SOURCES))) \
    $(patsubst build/dc/%.o,%.c,$(filter-out $(LWEXT4_OBJECTS),$(LOADER_OBJECTS))) \
    src/experimental/sci2/card.c src/experimental/sci2/reader.c src/experimental/sci2/sh4.c \
    src/loader/vmu_backing.c src/dreamcast/boot_sd.c src/dreamcast/boot_storage.c src/dreamcast/sci2_session.c \
    src/bootdisc/wraps.c src/bootdisc/exec.c src/bootdisc/origin.c src/bootdisc/rehearse.c src/bootdisc/check.c src/bootdisc/load.c src/bootdisc/session.c \
    src/bootdisc/ui.c src/bootdisc/draw.c src/bootdisc/pack.c src/bootdisc/disc_pack.c \
    src/bootmeasure/disc_table.c src/bootstage/stage1_load.c
# Version 4's loader gives way to src/bootdisc/load.c and session.c, its
# screens to src/bootdisc/ui.c and draw.c.
boot5_sources := $(filter-out src/dreamcast/bootstrap.c src/core/boot_ui.c src/dreamcast/boot_draw.c,$(boot5_sources))
ifeq ($(BOOT5_VARIANT),tools5)
boot5_sources += src/dreamcast/sci2_native.c src/bootdisc/folder.c
else
boot5_sources := $(filter-out src/core/report.c $(patsubst build/dc/%.o,%.c,$(BENCH_OBJECTS)),$(boot5_sources))
boot5_sources += third_party/miniz/miniz.c
endif
# No clearing of sound and video memory at start and at hand-over (wraps.c).
boot5_wraps := -Wl,--wrap=spu_init,--wrap=vid_init,--wrap=spu_shutdown,--wrap=vid_shutdown
boot5_objects := $(addprefix $(boot5_dir)/,$(boot5_sources:.c=.o) src/bootdisc/exec_asm.o $(LWEXT4_SOURCES:.c=.o) ff.o ffunicode.o)
boot5_flags := -DKUI_SCI2_BOOT=1 -DKUI_BOOT5=1 -Isrc/experimental/sci2 -Isrc/bootdisc
ifeq ($(BOOT5_VARIANT),disc5)
boot5_flags += -DKUI_BOOT_READONLY=1 -include config/boot-readonly.h
else
boot5_flags += -DKUI_BOOT_READONLY=0 -DKUI_BOOT5_TOOLS=1
endif
$(addprefix $(boot5_dir)/src/dreamcast/,boot_storage.o sci2_session.o sci2_native.o): private boot5_flags += -DKUI_SCI2_NATIVE_GUI=1 -DKUI_SCI2_FTP=1 -DKUI_SCI2_STORAGE_GUI=1
$(boot5_dir)/src/core/data.o: private boot5_flags += -DKUI_GUI_FAST_CRC32=1
$(boot5_dir)/src/dreamcast/ata_bus.o: private boot5_flags += -DKUI_ON_CONSOLE=1
$(boot5_dir)/src/core/ext4_boot.o: private boot5_flags += $(LWEXT4_CPPFLAGS)
$(boot5_dir)/third_party/lwext4/src/%.o: private boot5_flags += $(LWEXT4_CPPFLAGS)
ifeq ($(BOOT_PICTURES),4)
$(boot5_dir)/src/apps/boot_splash.o: private boot5_flags += -DKUI_BOOT_V5=1
$(boot5_dir)/src/apps/boot_splash.o: $(boot5_art)
else
$(boot5_dir)/src/apps/boot_splash.o: build/boot_splash_art.inc
endif
$(boot5_dir)/src/bootdisc/main.o: force-build-id
$(boot5_dir)/ff.o $(boot5_dir)/ffunicode.o: $(boot5_dir)/%.o: .deps/fatfs/source/%.c .deps/fatfs/source/ffconf.h config/boot5.mk
	@mkdir -p $(@D)
	kos-cc -std=c11 -Os -ffunction-sections -fdata-sections -MMD -MP $(CPPFLAGS) $(boot5_flags) -c $< -o $@
$(boot5_dir)/%.o: %.S config/boot5.mk
	@mkdir -p $(@D)
	kos-cc -c $< -o $@
$(boot5_dir)/%.o: %.c config/boot5.mk Makefile.dc
	@mkdir -p $(@D)
	kos-cc -std=c11 -Wall -Wextra $(if $(filter third_party/%,$<),,-Werror) -ffunction-sections -fdata-sections -MMD -MP $(CPPFLAGS) $(boot5_flags) $(if $(filter src/experimental/%,$<),,-Os) -c $< -o $@
$(boot5_dir)/bootstrap.elf: $(boot5_objects)
	kos-cc -o $@ $^ -Wl,--gc-sections,-Map,$(@:.elf=.map) $(boot5_wraps)
	python3 -B tools/record_build.py $@
$(boot5_dir)/bootstrap.bin: $(boot5_dir)/bootstrap.elf
	sh-elf-objcopy -O binary $< $@
.PHONY: boot5-image
boot5-image: $(boot5_dir)/bootstrap.bin
	python3 -B tools/runtime_package.py build $(boot5_dir)/bootstrap.elf $(boot5_dir)/program.kui --build-id "$(BUILD_ID)"
	LC_ALL=C python3 -B tests/test_boot5_link.py $(BOOT5_VARIANT)
	python3 -B tests/test_boot_exec.py $(BOOT5_VARIANT)
-include $(boot5_objects:.o=.d)
endif
