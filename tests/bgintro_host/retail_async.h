/* SPDX-License-Identifier: GPL-3.0-only */
/* The host test's stand-in for src/loader/retail_async.h: only what
 * src/experimental/bgtime/bg_intro.c reads (the timer's words, the GD
 * service, the scheduler's block counts). The console layout is the console
 * build's own; the linked report check reads it there. */
#ifndef BG_INTRO_HOST_RETAIL_ASYNC_H
#define BG_INTRO_HOST_RETAIL_ASYNC_H
#include <stdint.h>
struct kui_retail_gd {
    uint32_t token, command, lba, count, completed_bytes, pending;
};
struct kui_retail_async_region {
    uint32_t vector400[8];
    struct { struct kui_retail_gd service; } shared;
    struct { struct { uint32_t irq_blocks, call_blocks; } stats; } engine;
};
extern struct kui_retail_async_region kui_retail_async_region;
#endif
