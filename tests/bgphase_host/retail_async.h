/* SPDX-License-Identifier: GPL-3.0-only */
/* The phase breakdown's host stand-in for src/loader/retail_async.h: only
 * what src/experimental/bgtime/bg_phase.c reads. The console layout is the
 * console build's own (its rows are checked by tools/check_bgtime_report.py
 * --phase on the linked module). */
#ifndef BG_PHASE_HOST_RETAIL_ASYNC_H
#define BG_PHASE_HOST_RETAIL_ASYNC_H
#include <stdint.h>
#include <stdbool.h>
#define KUI_NATIVE_SDK_SCI_ROUTE 1
enum kui_sci_stream_result { KUI_SCI_STREAM_OK, KUI_SCI_STREAM_PENDING, KUI_SCI_STREAM_BUSY,
                             KUI_SCI_STREAM_OVERRUN };
enum kui_game_result { KUI_GAME_OK };
struct kui_retail_cursor { uint32_t done; };
struct kui_sci_stream_state { uint32_t state, position; };
struct kui_retail_gd { uint32_t token; };
struct kui_retail_async_region {
    struct { struct kui_sci_stream_state stream; struct kui_retail_gd service; } shared;
};
extern struct kui_retail_async_region kui_retail_async_region;
#endif
