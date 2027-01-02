# SPDX-License-Identifier: GPL-3.0-only
# Separate candidates. Never replace a pinned distribution input during a build.
include Makefile.dc
.DEFAULT_GOAL := boot-candidates
.PHONY: boot-candidates boot-ro boot-rw boot-v4 boot-v4-check boot-v4-cdi boot-measure boot-measure-check pack-times pack-times-check
# Prepare shared art before parallel sub-makes on a clean checkout.
boot-candidates: boot-ro boot-rw
boot-ro boot-rw: build/boot_splash_art.inc
v4_art := $(addprefix build/boot5/v4/,LastTrain.inc Afterglow.inc NightShift.inc)
build/boot5/v4/%.inc: resources/branding/boot-v4/%.png tools/build_boot_v4.py tools/build_splash.py
	python3 -B tools/build_boot_v4.py $* $@
boot-v4-check: $(v4_art)
	bash tests/run_boot_v4.sh
boot-v4: boot-v4-check
# Card tools that times a boot disc's own work, docs/boot-disc-measure.md.
boot-measure-check: boot-v4-check
	python3 -B tests/test_boot_measure.py
boot-measure: boot-measure-check
# Card tools that times compressed game sectors, docs/sector-pack-times.md.
pack-times-check: boot-v4-check
	python3 -B tests/test_pack_times.py
pack-times: pack-times-check
	$(MAKE) -f config/sci2-bootstrap.mk BOOT_VARIANT=pack boot-image
boot-ro boot-rw boot-v4 boot-measure:
	$(MAKE) -f config/sci2-bootstrap.mk BOOT_VARIANT=$(@:boot-%=%) boot-image

ifneq ($(BOOT_VARIANT),)
ifeq ($(filter ro rw v4 measure pack,$(BOOT_VARIANT)),)
$(error Invalid BOOT_VARIANT)
endif
boot_dir := build/boot5/$(BOOT_VARIANT)
boot_skip := src/dreamcast/sd.c src/loader/sd_reader.c src/loader/sci_sd_bus.c src/dreamcast/sci_sd_storage.c
boot_sources := $(filter-out $(boot_skip),$(SOURCES)) \
    $(patsubst build/dc/%.o,%.c,$(filter-out $(LWEXT4_OBJECTS),$(LOADER_OBJECTS))) \
    src/experimental/sci2/card.c src/experimental/sci2/reader.c src/experimental/sci2/sh4.c \
    src/loader/vmu_backing.c src/dreamcast/boot_sd.c src/dreamcast/boot_storage.c src/dreamcast/sci2_session.c
ifneq ($(BOOT_VARIANT),ro)
boot_sources += src/dreamcast/sci2_native.c
else
boot_sources := $(filter-out src/core/report.c $(patsubst build/dc/%.o,%.c,$(BENCH_OBJECTS)),$(boot_sources))
boot_sources += third_party/miniz/miniz.c
endif
ifeq ($(BOOT_VARIANT),measure)
boot_sources += src/bootmeasure/measure.c src/bootmeasure/disc_table.c src/bootstage/stage1_load.c
# The starter's own object, so its check is timed as the disc runs it. The
# link check also wants the whole starter, to compare it with the burned one.
$(boot_dir)/src/bootstage/stage1_load.o: build/stage1/stage1_load.o build/stage1/stage1.bin
	@mkdir -p $(@D)
	cp $< $@
endif
ifeq ($(BOOT_VARIANT),pack)
boot_sources += src/packtime/pack_time.c src/packtime/lz4_sector.c src/packtime/lzo_sector.c src/packtime/zx_sector.c
endif
boot_objects := $(addprefix $(boot_dir)/,$(boot_sources:.c=.o) $(LWEXT4_SOURCES:.c=.o) ff.o ffunicode.o)
ifeq ($(BOOT_VARIANT),pack)
boot_objects += $(boot_dir)/src/packtime/zx_sector_sh4.o
endif
boot_flags := -DKUI_SCI2_BOOT=1 -DKUI_BOOT_READONLY=$(if $(filter ro,$(BOOT_VARIANT)),1,0) -Isrc/experimental/sci2
ifeq ($(BOOT_VARIANT),ro)
boot_flags += -include config/boot-readonly.h
endif
ifeq ($(BOOT_VARIANT),measure)
boot_flags += -DKUI_MEASURE_PROGRAM=1
endif
ifeq ($(BOOT_VARIANT),pack)
boot_flags += -DKUI_MEASURE_PROGRAM=1 -DKUI_PACK_TIMES=1
endif
$(addprefix $(boot_dir)/src/dreamcast/,boot_storage.o sci2_session.o sci2_native.o): private boot_flags += -DKUI_SCI2_NATIVE_GUI=1 -DKUI_SCI2_FTP=1 -DKUI_SCI2_STORAGE_GUI=1
$(boot_dir)/src/core/data.o: private boot_flags += -DKUI_GUI_FAST_CRC32=1
$(boot_dir)/src/dreamcast/ata_bus.o: private boot_flags += -DKUI_ON_CONSOLE=1
$(boot_dir)/src/core/ext4_boot.o: private boot_flags += $(LWEXT4_CPPFLAGS)
$(boot_dir)/third_party/lwext4/src/%.o: private boot_flags += $(LWEXT4_CPPFLAGS)
ifneq ($(filter v4 measure pack,$(BOOT_VARIANT)),)
$(boot_dir)/src/apps/boot_splash.o $(boot_dir)/src/dreamcast/boot_draw.o: private boot_flags += -DKUI_BOOT_V4=1
$(boot_dir)/src/apps/boot_splash.o: $(v4_art)
else
$(boot_dir)/src/apps/boot_splash.o: build/boot_splash_art.inc
endif
$(boot_dir)/src/dreamcast/main.o: force-build-id
$(boot_dir)/ff.o $(boot_dir)/ffunicode.o: $(boot_dir)/%.o: .deps/fatfs/source/%.c .deps/fatfs/source/ffconf.h config/sci2-bootstrap.mk
	@mkdir -p $(@D)
	kos-cc -std=c11 -Os -ffunction-sections -fdata-sections -MMD -MP $(CPPFLAGS) $(boot_flags) -c $< -o $@
$(boot_dir)/%.o: %.c config/sci2-bootstrap.mk Makefile.dc
	@mkdir -p $(@D)
	kos-cc -std=c11 -Wall -Wextra $(if $(filter third_party/%,$<),,-Werror) -ffunction-sections -fdata-sections -MMD -MP $(CPPFLAGS) $(boot_flags) $(if $(filter src/experimental/%,$<),,-Os) -c $< -o $@
ifeq ($(BOOT_VARIANT),pack)
# Readers are built for speed, so their unpackers are measured that way.
$(boot_dir)/src/packtime/lz4_sector.o $(boot_dir)/src/packtime/lzo_sector.o $(boot_dir)/src/packtime/zx_sector.o \
$(boot_dir)/third_party/minilzo/minilzo.o: $(boot_dir)/%.o: %.c config/sci2-bootstrap.mk Makefile.dc
	@mkdir -p $(@D)
	kos-cc -std=c11 -Wall -Wextra $(if $(filter third_party/%,$<),,-Werror) -ffunction-sections -fdata-sections -MMD -MP $(CPPFLAGS) $(boot_flags) -O2 -c $< -o $@
$(boot_dir)/%.o: %.S config/sci2-bootstrap.mk
	@mkdir -p $(@D)
	kos-cc $(CPPFLAGS) $(boot_flags) -c $< -o $@
endif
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

# Leave the V3 target, pinned MIL-CD template and both Card tools builds intact.
boot-v4-cdi: boot-v4
	python3 -B tools/rebuild_boot_v3.py --bootstrap build/boot5/v4/bootstrap.bin --output build/boot5/V4-$(BUILD_ID).cdi
	python3 -B tests/test_rebuild_boot_v3.py --bootstrap build/boot5/v4/bootstrap.bin --cdi build/boot5/V4-$(BUILD_ID).cdi
