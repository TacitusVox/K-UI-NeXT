/* SPDX-License-Identifier: GPL-3.0-only */
/* The read-boundary timeline's host stand-in for src/loader/retail_async.h:
 * only what src/experimental/bgtime/bg_bound.c reads. The console layout is
 * the console build's own (its rows are checked by
 * tools/check_bgtime_report.py --bound on the linked module). */
#ifndef BG_BOUND_HOST_RETAIL_ASYNC_H
#define BG_BOUND_HOST_RETAIL_ASYNC_H
#include <stdint.h>
#include <stdbool.h>
enum kui_sci_stream_result { KUI_SCI_STREAM_OK, KUI_SCI_STREAM_PENDING, KUI_SCI_STREAM_BUSY,
                             KUI_SCI_STREAM_OVERRUN };
struct kui_sci_stream_state { uint32_t state, position; };
struct kui_retail_gd { uint32_t token, command, pending; };
struct kui_retail_async_region {
    struct { struct kui_sci_stream_state stream; struct kui_retail_gd service; } shared;
};
extern struct kui_retail_async_region kui_retail_async_region;
#endif
