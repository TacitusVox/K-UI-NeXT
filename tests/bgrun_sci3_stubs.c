/* SPDX-License-Identifier: GPL-3.0-only */
/* SCI3's own stream checks (tests/test_sci3_stream.c) never start a run; the
 * run's host hooks only have to exist for them to link with KUI_BG_RUN=1. */
#include <stdint.h>
#include <stdlib.h>
uint8_t sci3_host_run_byte(uint32_t address);
const uint8_t *sci3_host_run_block(uint32_t address);
void sci3_host_run_purge(uint32_t address, uint32_t bytes);
uint8_t sci3_host_run_byte(uint32_t address) { (void)address; abort(); }
const uint8_t *sci3_host_run_block(uint32_t address) { (void)address; abort(); }
void sci3_host_run_purge(uint32_t address, uint32_t bytes) { (void)address; (void)bytes; abort(); }
