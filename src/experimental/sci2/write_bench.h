/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by Michael Goers (TacitusVox)
 * Standalone write comparison. The reference owns all filesystem work.
 */
#ifndef KUI_SCI2_WRITE_BENCH_H
#define KUI_SCI2_WRITE_BENCH_H

#include "kui/media.h"

enum tx_mode {
    TX_REFERENCE, TX_PIPELINE, TX_FRAME, TX_REUSE, TX_HINT, TX_BOTH,
    TX_PROFILE_PIPE, TX_PROFILE_BOTH, TX_MODES
};

static inline bool tx_hint(enum tx_mode mode) {
    return mode == TX_HINT || mode == TX_BOTH || mode == TX_PROFILE_BOTH;
}

static inline bool tx_profile(enum tx_mode mode) {
    return mode == TX_PROFILE_PIPE || mode == TX_PROFILE_BOTH;
}

struct tx_counts {
    uint32_t blocks, busy_bytes, hints, unsupported;
    uint32_t ready_us, max_ready_us, ready_calls;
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
