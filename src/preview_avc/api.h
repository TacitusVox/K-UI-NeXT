/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_AVC_API_H
#define KUI_AVC_API_H
#include "clip.h"

/* Decoder input is the verified prefix of the indexed MP4. All callbacks
 * return non-zero on success. Output is one complete sequential KPV2. */
struct kui_avc_io {
    void *ctx;
    int (*read)(void *ctx, uint32_t offset, void *data, uint32_t size);
    int (*write)(void *ctx, const void *data, uint32_t size);
    int (*progress)(void *ctx, unsigned completed, unsigned total);
};
int kui_avc_decode_clip(const struct kui_avc_io *io, const struct kui_avc_clip *clip);
/* Host reference path, with the complete generated catalogue. */
int kui_avc_decode(const struct kui_avc_io *io, unsigned index);
#endif
