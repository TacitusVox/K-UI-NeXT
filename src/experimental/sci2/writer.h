/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by Michael Goers (TacitusVox)
 */
#ifndef KUI_SCI2_WRITER_H
#define KUI_SCI2_WRITER_H

#include "sci2.h"

/* Zero-initialize, then supply both TX callbacks or neither for PIO.
 * start borrows one reversed 512-byte slot until finish succeeds. Both
 * callbacks use card->io.ctx. Keep the writer allocated through reset
 * after a failed transfer. pipeline prepares the next slot during DMA. */
struct sci2_writer {
    bool (*start)(void *ctx, const uint8_t *wire);
    enum sci2_result (*finish)(void *ctx);
    bool pipeline;
    /* Cumulative command attempts, accepted blocks after busy release,
     * and non-idle bytes while polling busy. Only SCI2_OK after CMD13
     * establishes completion of the request. */
    uint32_t singles, multis, blocks, busy_bytes;
    _Alignas(32) uint8_t wire[2][512];
};

/* Hold exclusive access and supply count * 512 immutable bytes disjoint
 * from the card and writer. A failed write may have changed the medium.
 * Never retry a suffix based on the counters or advance a checkpoint. */
enum sci2_result sci2_write(struct sci2_writer *w, struct sci2_card *c,
                            uint32_t lba, uint32_t count, const void *src);
enum sci2_result sci2_sync(struct sci2_card *c);

#endif
