/* SPDX-License-Identifier: GPL-3.0-only */
/* The host test's stand-in for src/loader/retail_async.h: only what
 * src/experimental/bgtime/bg_time.c reads. The console layout is checked by
 * the console build itself (bg_time.c's static assertion on vector400). */
#ifndef BG_TIME_HOST_RETAIL_ASYNC_H
#define BG_TIME_HOST_RETAIL_ASYNC_H
#include <stdint.h>
#define KUI_NATIVE_SDK_SCI_ROUTE 1
struct kui_retail_gd {
    uint32_t token, command, lba, count, completed_bytes, pending;
    struct { uint32_t calls, sectors_read; } diag;
};
struct kui_retail_async_region {
    uint32_t vector400[8];
    struct { struct kui_retail_gd service; } shared;
};
extern struct kui_retail_async_region kui_retail_async_region;
#endif
