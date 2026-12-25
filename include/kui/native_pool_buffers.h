/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_POOL_BUFFERS_H
#define KUI_NATIVE_POOL_BUFFERS_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* Programs whose two controller buffers come from the game's own heap
 * (docs/cdda-4-wheel-thunder-study.md, 2.2 and 2.3): 4 Wheel Thunder, Europe
 * and US, as the short start hands them over (native_short_start.h). The
 * start-up asks for the same blocks in the same order at every start, from a
 * pool with fixed ends, so the addresses never change. The reader's live
 * check compares them with the game's two cells and with the driver's own
 * records before it uses them. K-UI's record builder and launch check only;
 * never a reader's recipe. */
#define KUI_POOL_BUFFERS_EU_SHA {0xfd,0xde,0x61,0x98,0x90,0x1e,0x5a,0xd7,0xa0,0x19,0x69,0xd4,0x70,0x5b,0xb0,0x9d, \
                                 0x42,0xe2,0xf8,0x6b,0xfe,0x2b,0xb0,0x51,0xbd,0x8a,0xd4,0xec,0x9e,0x90,0x50,0x9d}
#define KUI_POOL_BUFFERS_US_SHA {0x0f,0x51,0x36,0xa1,0x63,0x4d,0xef,0x80,0x45,0xb2,0xe2,0x8b,0x6f,0x62,0x73,0xd7, \
                                 0xd0,0x5e,0x35,0x1e,0xd1,0x27,0x3a,0xaf,0x13,0x71,0xbd,0xdf,0xa6,0xbf,0xb2,0x5f}
struct kui_native_pool_buffers {
    uint32_t bytes;uint8_t sha256[32];
    /* The controller's JSR; `cell` holds the receive buffer, cell+4 the send
     * buffer; the two buffers. */
    uint32_t call,cell,rx,tx;
    /* The heap start behind the start-up row's JSR: the first jump and its
     * load, the second routine and its load of the slot, and the slot. */
    uint32_t relay,relay_load,routine,slot_load,slot;
};
static inline const struct kui_native_pool_buffers *kui_native_pool_buffers_image(size_t bytes,const uint8_t sha256[32]) {
    static const struct kui_native_pool_buffers rows[]={
        {3629280u,KUI_POOL_BUFFERS_EU_SHA,0x8c01b1b4u,0x8c186108u,0x8ce486a0u,0x8ce3c680u,
            0x8c015eb8u,0x8c015ebeu,0x8c01a9e0u,0x8c01a9eeu,0x8c01aa58u},
        {3629088u,KUI_POOL_BUFFERS_US_SHA,0x8c01b19cu,0x8c186048u,0x8ce486a0u,0x8ce3c680u,
            0x8c015eb8u,0x8c015ebeu,0x8c01a9c8u,0x8c01a9d6u,0x8c01aa40u}};
    if(sha256)for(size_t i=0;i<sizeof(rows)/sizeof(rows[0]);i++)
        if(rows[i].bytes==bytes && !memcmp(rows[i].sha256,sha256,32u))return &rows[i];
    return NULL;
}
#endif
