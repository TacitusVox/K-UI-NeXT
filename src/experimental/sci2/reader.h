/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI by TacitusVox
 */
#ifndef KUI_SCI2_READER_H
#define KUI_SCI2_READER_H

#include "sci2.h"

/* Both slots are private to the driver. Size can be reduced at build time
 * for a different latency/memory budget. Recompile all users together. */
#ifndef SCI2_BURST_BLOCKS
#define SCI2_BURST_BLOCKS 128u
#endif
_Static_assert(SCI2_BURST_BLOCKS >= 2 && SCI2_BURST_BLOCKS <= 128,
               "unsupported SCI2 burst length");

/* 512 data + 2 CRC, then a token and an allowance of 3 fill bytes.
 * The parser determines actual boundaries. This is only a DMA budget. */
#define SCI2_CAPTURE_BYTES(n) (((n) * 518u + 63u) & ~31u)

struct sci2_reader {
    uint16_t crc[256];
    uint8_t reverse[256];
    bool prepared;
    /* Last request, including any PIO recovery. */
    uint32_t bursts, pio_blocks, max_gap;
    _Alignas(32) uint8_t slots[2][SCI2_CAPTURE_BYTES(SCI2_BURST_BLOCKS)];
};

void sci2_prepare(struct sci2_reader *reader);
/* Transfer count*512 bytes to a disjoint buffer. Caller serializes access
 * and must discard the entire output on failure. Active DMA is never retried.
 * A protocol error may require reinitializing the card. */
enum sci2_result sci2_read(struct sci2_reader *reader, struct sci2_card *card,
                           uint32_t lba, uint32_t count, void *out);

#endif
