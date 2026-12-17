/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by TacitusVox
 */
#ifndef KUI_SCI2_WRITER_H
#define KUI_SCI2_WRITER_H

#include "sci2.h"

/* Zero-initialize once per card lease. Leave TX callbacks unset for PIO.
 * For DMA pair finish with either start (512 reversed data bytes) or frame
 * (515 reversed bytes including token and CRC). Both use card->io.ctx and
 * borrow a slot until finish succeeds. Keep the writer allocated through
 * reset after a failed transfer. pipeline prepares the next slot during DMA. */
struct sci2_writer {
    bool (*start)(void *ctx, const uint8_t *wire);
    bool (*frame)(void *ctx, const uint8_t *wire);
    enum sci2_result (*finish)(void *ctx);
    /* Optional frame callbacks. finish_reply drains DMA and clocks exactly
     * one SD-order reply byte, possibly 0xff. Plain finish is still required
     * to drain without clocking a reply if preparation failed. poll runs
     * only after a valid data response. Clock at most limit bytes, reporting
     * non-idle bytes in *busy and success only after receiving 0xff. */
    enum sci2_result (*finish_reply)(void *ctx, uint8_t *first);
    enum sci2_result (*poll)(void *ctx, uint32_t limit, uint32_t *busy);
    uint32_t reply_calls, poll_calls;
    /* Optional cache writeback for the next pipelined frame while the
     * current DMA runs. frame handles the first slot on its own. */
    bool (*prepare)(void *ctx, const uint8_t *wire);
    bool pipeline;
    /* Opt in only for a disposable extent. If a hinted write is interrupted
     * the untransmitted part of the range may also have changed. */
    bool preerase;
    /* Opt in for a single preview fetch. Only an accepted data block
     * may wait past the normal poll budget. Never replay the write. */
    bool preview_wait, late_ready;
    /* Optional monotonic clock modulo 2^32. Time complete ready polls,
     * including SPI overhead, with two clock reads per wait. */
    uint32_t (*ticks)(void);
    uint64_t ready_ticks; /* A full run may span multiple clock wraps. */
    uint32_t max_ready_ticks, ready_calls;
    /* A zero threshold disables the long-wait breakdown. A long wait
     * contributes its entire duration, not just the excess. */
    uint32_t slow_threshold, slow_calls;
    uint64_t slow_ticks;
    /* Accepted ACMD23 hints. A clean illegal-command response disables
     * further hints for this lease and sets unsupported to one. */
    uint32_t hints, unsupported;
    /* Cumulative command attempts, accepted blocks after busy release,
     * and non-idle bytes while polling busy. Only SCI2_OK after CMD13
     * establishes completion of the request. */
    uint32_t singles, multis, blocks, busy_bytes;
    /* Optional, prepared and retained throughout the lease. */
    const struct sci2_reader *tables;
    _Alignas(32) uint8_t wire[2][544]; /* Never DMA the cache-line padding. */
};

/* Hold exclusive access and supply count * 512 immutable bytes disjoint
 * from the card and writer. A failed write may have changed the medium.
 * Never retry a suffix based on the counters or advance a checkpoint. */
enum sci2_result sci2_write(struct sci2_writer *w, struct sci2_card *c,
                            uint32_t lba, uint32_t count, const void *src);
enum sci2_result sci2_sync(struct sci2_card *c);

#endif
