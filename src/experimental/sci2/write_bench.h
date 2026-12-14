/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by Michael Goers (TacitusVox)
 * Standalone write comparison. The reference owns all filesystem work.
 */
#ifndef KUI_SCI2_WRITE_BENCH_H
#define KUI_SCI2_WRITE_BENCH_H

#include "kui/media.h"

enum tx_mode { TX_REFERENCE, TX_SERIAL, TX_PIPELINE, TX_MODES };

struct tx_counts {
    uint32_t blocks, busy_bytes;
};

struct tx_bench {
    /* Every successful open gets exactly one close. Both check ownership.
     * close() reports only writes completed on this lease. */
    const char *(*open)(enum tx_mode mode, struct kui_media_ops *media);
    const char *(*close)(struct tx_counts *out);
    uint64_t (*now_us)(void);
    void (*line)(unsigned row, const char *fmt, ...);
    void (*record)(const char *fmt, ...);
};

const char *sci2_write_bench(const struct tx_bench *ops, uint32_t sample_lba,
                             uint64_t capacity, bool *quarantined);

#endif
