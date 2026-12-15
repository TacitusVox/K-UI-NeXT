/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by TacitusVox
 */
#ifndef KUI_SCI2_READER_H
#define KUI_SCI2_READER_H

#include "sci2.h"
#include <stddef.h>

/* 512 data + 2 CRC, then a token and an allowance of 3 fill bytes.
 * The parser determines actual boundaries. This is only a DMA budget. */
#define SCI2_CAPTURE_BYTES(n) (((n) * 518u + 63u) & ~31u)
#define SCI2_SLOT_BYTES(n) (2u * SCI2_CAPTURE_BYTES(n))
#define SCI2_WORKSPACE_BYTES(n) (sizeof(struct sci2_reader) + SCI2_SLOT_BYTES(n))

struct sci2_reader {
    _Alignas(32) uint16_t crc[256];
    uint8_t reverse[256];
    uint8_t *slots;
    uint32_t burst_blocks;
    /* Last request. pio_blocks includes planned tails and short-capture
     * recovery. A tail can include the reserved final block on the card. */
    uint32_t bursts, pio_blocks, tail_blocks, max_gap;
    uint32_t dma_retries; /* Included in bursts. Each covers the final two blocks. */
};

/* Opt in after card init. Keep this zero-initialized state for one card
 * session. Offsets are successful 512-byte reads, including metadata.
 * A recovery requires a fully checked streaming request after a gap. */
struct sci2_recovery {
    uint64_t read_blocks, stream_blocks, first_gap_after;
    uint32_t attempts, recoveries, delay, clean;
};

/* Effective burst ceiling for a prepared reader on this card. */
uint32_t sci2_burst_limit(const struct sci2_reader *reader, const struct sci2_card *card);

/* Prepare only while idle. Supply separate 32-byte-aligned storage of at
 * least SCI2_SLOT_BYTES(blocks) bytes for the two DMA slots, blocks 2..128.
 * Keep it reserved until all reads complete or a poisoned port is reset. */
bool sci2_prepare(struct sci2_reader *reader, uint8_t *slots, size_t bytes, uint32_t blocks);
/* Transfer count*512 bytes to a disjoint buffer. Caller serializes access
 * and must discard the entire output on failure. Active DMA is never retried.
 * A protocol error may require reinitializing the card. */
enum sci2_result sci2_read(struct sci2_reader *reader, struct sci2_card *card,
                           uint32_t lba, uint32_t count, void *out);

/* Use a single CMD18 over multiple slot captures on cards with stable
 * framing. Same output and ownership contract as sci2_read. */
enum sci2_result sci2_read_stream(struct sci2_reader *reader, struct sci2_card *card,
                                  uint32_t lba, uint32_t count, void *out);

#endif
