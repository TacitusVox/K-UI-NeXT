# SPDX-License-Identifier: GPL-3.0-only
# Separate candidates. Never replace a pinned distribution input during a build.
include Makefile.dc
.DEFAULT_GOAL := boot-candidates
.PHONY: boot-candidates boot-ro boot-rw
# Prepare shared art before parallel sub-makes on a clean checkout.
boot-candidates: boot-ro boot-rw
boot-ro boot-rw: build/boot_splash_art.inc
boot-ro boot-rw:
	$(MAKE) -f config/sci2-bootstrap.mk BOOT_VARIANT=$(@:boot-%=%) boot-image

ifneq ($(BOOT_VARIANT),)
ifeq ($(filter ro rw,$(BOOT_VARIANT)),)
$(error Invalid BOOT_VARIANT)
endif
boot_dir := build/boot5/$(BOOT_VARIANT)
boot_skip := src/dreamcast/sd.c src/loader/sd_reader.c src/loader/sci_sd_bus.c src/dreamcast/sci_sd_storage.c
boot_sources := $(filter-out $(boot_skip),$(SOURCES)) \
    $(patsubst build/dc/%.o,%.c,$(filter-out $(LWEXT4_OBJECTS),$(LOADER_OBJECTS))) \
    src/experimental/sci2/card.c src/experimental/sci2/reader.c src/experimental/sci2/sh4.c \
    src/loader/vmu_backing.c src/dreamcast/boot_sd.c src/dreamcast/boot_storage.c src/dreamcast/sci2_session.c
ifeq ($(BOOT_VARIANT),rw)
boot_sources += src/dreamcast/sci2_native.c
else
boot_sources := $(filter-out src/core/report.c $(patsubst build/dc/%.o,%.c,$(BENCH_OBJECTS)),$(boot_sources))
boot_sources += third_party/miniz/miniz.c
endif
boot_objects := $(addprefix $(boot_dir)/,$(boot_sources:.c=.o) $(LWEXT4_SOURCES:.c=.o) ff.o ffunicode.o)
boot_flags := -DKUI_SCI2_BOOT=1 -DKUI_BOOT_READONLY=$(if $(filter ro,$(BOOT_VARIANT)),1,0) -Isrc/experimental/sci2
ifeq ($(BOOT_VARIANT),ro)
boot_flags += -include config/boot-readonly.h
endif
$(addprefix $(boot_dir)/src/dreamcast/,boot_storage.o sci2_session.o sci2_native.o): private boot_flags += -DKUI_SCI2_NATIVE_GUI=1 -DKUI_SCI2_FTP=1 -DKUI_SCI2_STORAGE_GUI=1
$(boot_dir)/src/core/data.o: private boot_flags += -DKUI_GUI_FAST_CRC32=1
$(boot_dir)/src/dreamcast/ata_bus.o: private boot_flags += -DKUI_ON_CONSOLE=1
$(boot_dir)/src/core/ext4_boot.o: private boot_flags += $(LWEXT4_CPPFLAGS)
$(boot_dir)/third_party/lwext4/src/%.o: private boot_flags += $(LWEXT4_CPPFLAGS)
$(boot_dir)/src/apps/boot_splash.o: build/boot_splash_art.inc
$(boot_dir)/src/dreamcast/main.o: force-build-id
$(boot_dir)/ff.o $(boot_dir)/ffunicode.o: $(boot_dir)/%.o: .deps/fatfs/source/%.c .deps/fatfs/source/ffconf.h config/sci2-bootstrap.mk
	@mkdir -p $(@D)
	kos-cc -std=c11 -Os -ffunction-sections -fdata-sections -MMD -MP $(CPPFLAGS) $(boot_flags) -c $< -o $@
$(boot_dir)/%.o: %.c config/sci2-bootstrap.mk Makefile.dc
	@mkdir -p $(@D)
	kos-cc -std=c11 -Wall -Wextra $(if $(filter third_party/%,$<),,-Werror) -ffunction-sections -fdata-sections -MMD -MP $(CPPFLAGS) $(boot_flags) $(if $(filter src/experimental/%,$<),,-Os) -c $< -o $@
$(boot_dir)/bootstrap.elf: $(boot_objects)
	kos-cc -o $@ $^ -Wl,--gc-sections,-Map,$(@:.elf=.map)
	python3 -B tools/record_build.py $@
$(boot_dir)/bootstrap.bin: $(boot_dir)/bootstrap.elf
	sh-elf-objcopy -O binary $< $@
.PHONY: boot-image
boot-image: $(boot_dir)/bootstrap.bin
	python3 -B tools/runtime_package.py build $(boot_dir)/bootstrap.elf $(boot_dir)/tools.kui --build-id "$(BUILD_ID)"
	LC_ALL=C python3 -B tests/test_sci2_boot_link.py $(BOOT_VARIANT)
-include $(boot_objects:.o=.d)
endif


.PHONY: boot-check boot-cdi
boot-check:
	bash tests/run_boot_sd.sh
	bash tests/test_boot_bench_adapter.sh
	bash tests/run_sci2_boot.sh

# Uses the identical checked RW program as Card tools, without its SD header.
# A unique output is required so a rerun cannot replace a burn candidate.
boot-cdi: boot-rw
	python3 -B tools/rebuild_boot_v3.py --bootstrap build/boot5/rw/bootstrap.bin --output build/boot5/SCI2-$(BUILD_ID).cdi
	python3 -B tests/test_rebuild_boot_v3.py --bootstrap build/boot5/rw/bootstrap.bin --cdi build/boot5/SCI2-$(BUILD_ID).cdi
