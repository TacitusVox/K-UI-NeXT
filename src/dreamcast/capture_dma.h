/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_CAPTURE_DMA_H
#define KUI_CAPTURE_DMA_H
#include "platform.h"

/* The capture and benchmark workers both overlap optical reads with SD
 * writes. IDE shares G1 with the GD-ROM, so complete the transfer before
 * the caller can write and save its result until the matching end call. */
struct capture_dma {
    bool serialized;
    enum kui_read_result result;
};

static inline bool capture_read_begin(void *ctx,uint32_t fad,unsigned sectors,uint8_t *out) {
    struct capture_dma *dma=ctx;
    if(dma->serialized || !kui_disc_read_begin(ctx,fad,sectors,out)) return false;
    if(kui_storage_active()==KUI_STORAGE_IDE) {
        dma->result=kui_disc_read_end(ctx);
        dma->serialized=true;
    }
    return true;
}

static inline enum kui_read_result capture_read_end(void *ctx) {
    struct capture_dma *dma=ctx;
    if(!dma->serialized) return kui_disc_read_end(ctx);
    dma->serialized=false;
    return dma->result;
}
#endif
