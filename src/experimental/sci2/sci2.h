/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by TacitusVox
 */
#ifndef KUI_SCI2_H
#define KUI_SCI2_H

#include <stdbool.h>
#include <stdint.h>

enum sci2_result {
    SCI2_OK, SCI2_BUSY, SCI2_IO, SCI2_TIMEOUT, SCI2_SHORT, SCI2_CRC,
    SCI2_TOKEN, SCI2_ARGUMENT, SCI2_RANGE, SCI2_CARD, SCI2_PROTOCOL,
    SCI2_POISONED
};

/* A selected card stays selected across command mode and a receive burst.
 * exchange uses SD byte order. start captures bit-reversed bytes in whole
 * 32-byte cache lines. The buffer is inaccessible until finish succeeds.
 * Keep the port and all buffers reserved until reset after SCI2_POISONED. */
struct sci2_io {
    void *ctx;
    bool (*select)(void *ctx, bool selected);
    bool (*fast)(void *ctx, bool fast);
    bool (*exchange)(void *ctx, uint8_t tx, uint8_t *rx);
    /* Clock n idle bytes and store them raw, still bit-reversed. A failure
     * poisons the port as exchange does. */
    bool (*receive)(void *ctx, uint8_t *raw, uint32_t n);
    bool (*start)(void *ctx, uint8_t *wire, uint32_t size);
    enum sci2_result (*finish)(void *ctx);
    /* Optional exact capture. The final raw byte comes from RDR. The
     * caller reserves complete cache lines through the end of the slot. */
    bool (*start_stream)(void *ctx, uint8_t *wire, uint32_t bytes);
};

struct sci2_card {
    struct sci2_io io;
    uint64_t blocks; /* Never beyond the last addressable sector. */
    bool ready, block_addressed, active, poisoned;
    bool wide_gap; /* Learned from this card's CMD18 frames. Cleared by init. */
    uint8_t stream_gap; /* 0 unknown, 1..7 observed, 255 use regular captures. */
    uint32_t commands, stream_arms, stream_restarts;
    struct sci2_recovery *recovery; /* Optional, cleared by sci2_card_init. */
    /* Optional work on disjoint CPU-owned memory during an active DMA.
     * TX passes zero, RX the size of a long arm in sectors. No I/O, OS
     * calls, blocking or access to card state. Caller clears after I/O. */
    void (*on_dma)(void *arg, uint32_t rx_blocks);
    void *arg;
};

/* Zero-initialize descriptors before first use. All calls require exclusive
 * access to a single bus. No user buffers are valid on a failed request. */
enum sci2_result sci2_card_init(struct sci2_card *c, const struct sci2_io *io);
enum sci2_result sci2_read_pio(struct sci2_card *c, uint32_t lba,
                               uint32_t count, void *out);
enum sci2_result sci2_begin(struct sci2_card *c, uint32_t lba, uint32_t count);
enum sci2_result sci2_stop(struct sci2_card *c);

#endif
