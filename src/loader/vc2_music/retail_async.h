/* SPDX-License-Identifier: GPL-3.0-only */
/* The card driver (src/experimental/sci3/sci3.c, its Windows CE form) finds
 * its two states under the background reader's name. Virtua Cop 2's music
 * (docs/smash-vc2-music-spec.md) has no such reader: here they stand alone. */
#ifndef KUI_VC2_MUSIC_RETAIL_ASYNC_H
#define KUI_VC2_MUSIC_RETAIL_ASYNC_H
#include "sci_stream.h"
#include "sci_sd_bus.h"
struct kui_vc2_music_card {
    struct {
        struct kui_sci_sd_port port;
        struct kui_sci_stream_state stream;
    } shared;
};
extern struct kui_vc2_music_card kui_retail_async_region;
#endif
