# SPDX-License-Identifier: GPL-3.0-only
# Sizing prototype of the lean virtual VMU module. Builds no K-UI module.
# make ROOT=<repository> BUILD=<scratch folder> [all|test]
ROOT ?= ../../..
BUILD ?= /tmp/kui-lean
CC_SH = sh-elf-gcc
# The worker's own flags (Makefile.vmu-native-vmu-lite-paced), without its switches.
SHFLAGS = -std=c11 -Os -g -Wall -Wextra -Werror -m4-single -ml -mdiv=call-div1 \
 -mfixed-range=fr0-fr15,fpul-fpul -ffreestanding -fno-builtin -fno-stack-protector -fno-pic \
 -ffunction-sections -fdata-sections -fno-jump-tables -fstack-usage -fcallgraph-info=su \
 -DKUI_RETAIL_FAST_IO=1 -DKUI_RETAIL_MANIFEST_SLOTS=1 -I$(ROOT)/include -I$(ROOT)/src/loader -Isrc
LINK = -nostdlib -Wl,--gc-sections -Wl,--relax -Tsrc/lean.ld \
 -Wl,--defsym,_kui_vmu_observe_sd_lease=0x8c004000 -Wl,--defsym,_lean_reader_stop=0x8c004004
CARD = $(ROOT)/src/core/vmu_emulation.c $(ROOT)/src/core/retail_image.c $(ROOT)/src/loader/minic.c
ACCEPTED = $(ROOT)/src/core/vmu_durable.c $(ROOT)/src/core/vmu_store.c $(ROOT)/src/loader/vmu_backing.c \
 $(ROOT)/src/loader/sd_reader.c $(ROOT)/src/dreamcast/sci_sd_storage.c
OWN = src/lean_list.c src/lean_card.c src/lean_sd.c src/lean_exports.c
TRAP = src/lean_trap.c src/lean_trap_entry.S
# name:switches
VARIANTS = accepted safe crc16 trap trap-crc16 no-readdress no-table no-identity no-journal bare
F_safe =
F_accepted = -DLEAN_ACCEPTED=1
F_crc16 = -DLEAN_TABLE=16
F_trap = -DLEAN_TRAP=1
F_trap-crc16 = -DLEAN_TRAP=1 -DLEAN_TABLE=16
F_no-readdress = -DLEAN_READDRESS=0
F_no-table = -DLEAN_TABLE=0
F_no-identity = -DLEAN_IDENTITY=0
F_no-journal = -DLEAN_JOURNAL=0
F_bare = -DLEAN_READDRESS=0 -DLEAN_TABLE=0 -DLEAN_IDENTITY=0 -DLEAN_JOURNAL=0
all: $(VARIANTS:%=$(BUILD)/%.elf)
define variant
$(BUILD)/$(1).elf: $(OWN) $(ACCEPTED) $(TRAP) $(CARD) src/lean.h src/lean.ld Makefile
	mkdir -p $(BUILD)/$(1)
	cd $(BUILD)/$(1) && rm -f *.o *.ci *.su && $(CC_SH) $(SHFLAGS:-I%=-I$(CURDIR)/%) $(F_$(1)) -c \
	 $(addprefix $(CURDIR)/,$(if $(findstring ACCEPTED,$(F_$(1))),src/lean_list.c src/lean_exports.c $(ACCEPTED),$(OWN)) $(CARD) $(if $(findstring TRAP,$(F_$(1))),$(TRAP)))
	$(CC_SH) -m4-single -ml $(LINK) -Wl,--defsym,__lean_stack=$(or $(STACK),0) -Wl,-Map,$(BUILD)/$(1).map \
	 $(BUILD)/$(1)/*.o -lgcc -o $$@
endef
$(foreach v,$(VARIANTS),$(eval $(call variant,$(v))))
HOSTCC ?= cc
HOSTFLAGS = -std=gnu11 -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover=all \
 -DLEAN_HOST_TEST -DKUI_RETAIL_FAST_IO=1 -I$(ROOT)/include -I$(ROOT)/src/loader -Isrc
test: $(BUILD)/test-lean-32 $(BUILD)/test-lean-16
	$(BUILD)/test-lean-32
	$(BUILD)/test-lean-16
$(BUILD)/test-lean-%: tests/test_lean.c $(OWN) src/lean.h
	mkdir -p $(BUILD)
	$(HOSTCC) $(HOSTFLAGS) -DLEAN_TABLE=$* tests/test_lean.c src/lean_list.c src/lean_card.c src/lean_sd.c \
	 $(ROOT)/src/core/vmu_emulation.c $(ROOT)/src/core/vmu_store.c $(ROOT)/src/core/retail_image.c -o $@
.PHONY: all test
