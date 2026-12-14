/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by Michael Goers (TacitusVox)
 * Standalone write comparison. The reference owns all filesystem work.
 */
#ifndef KUI_SCI2_WRITE_BENCH_H
#define KUI_SCI2_WRITE_BENCH_H

#include "kui/media.h"

enum tx_mode {
    TX_REFERENCE, TX_HOLD, TX_POLL, TX_REPLY, TX_BOTH,
    TX_PROFILE_HOLD, TX_PROFILE_POLL, TX_PROFILE_REPLY, TX_PROFILE_BOTH, TX_MODES
};

/* Profile the exact same strategy with only the ready timer added. */
static inline bool tx_profile(enum tx_mode mode) {
    return mode >= TX_PROFILE_HOLD;
}

static inline enum tx_mode tx_strategy(enum tx_mode mode) {
    return tx_profile(mode) ? mode - TX_PROFILE_HOLD + TX_HOLD : mode;
}

static inline bool tx_reply(enum tx_mode mode) {
    return tx_strategy(mode) == TX_REPLY || tx_strategy(mode) == TX_BOTH;
}

static inline bool tx_poll(enum tx_mode mode) {
    return tx_strategy(mode) == TX_POLL || tx_strategy(mode) == TX_BOTH;
}

struct tx_counts {
    uint32_t blocks, busy_bytes, reply_calls, poll_calls;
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
