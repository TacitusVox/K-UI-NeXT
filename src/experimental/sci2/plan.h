/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2. The same read schedule drives the console and host checks.
 */
#ifndef KUI_SCI2_PLAN_H
#define KUI_SCI2_PLAN_H

#include "sample.h"

enum { MIXED = 0, STEP = 64, SEQUENTIAL = SAMPLE_SECTORS, VISITS = 128,
       GAME_BLOCKS = 12, AUDIO_BLOCKS = 2, AUDIO_START = SAMPLE_SECTORS - VISITS * AUDIO_BLOCKS,
       AUDIO_BYTES_S = 2352 * 75, AUDIO_FIFO_BYTES = 8192, WINDOW_US = 3000 };
_Static_assert(VISITS * GAME_BLOCKS <= AUDIO_START, "Keep the two streams disjoint");
_Static_assert(VISITS % 4 == 0 && 2 * 4 * AUDIO_BLOCKS * 512 <= AUDIO_FIFO_BYTES,
               "Two maximum audio batches must fit the FIFO");

struct request { uint32_t offset, blocks; };

/* A normal pattern specifies blocks per call. Zero means alternating streams. */
static inline unsigned calls(unsigned pattern) {
    if (pattern == MIXED) return VISITS * 2;
    if (pattern == SEQUENTIAL || pattern == STEP) return SAMPLE_SECTORS / pattern;
    return VISITS;
}

/* Group adjacent visits without changing the bytes read from either region. */
static inline unsigned batch_calls(unsigned pattern, unsigned batch) {
    if (pattern != MIXED) return calls(pattern);
    if (batch != 1 && batch != 2 && batch != 4) return 0;
    return 2u * VISITS / batch;
}

static inline struct request batch_request(unsigned pattern, unsigned batch, unsigned i) {
    if (pattern == MIXED) {
        if (i >= batch_calls(pattern, batch)) return (struct request){0};
        unsigned blocks = (i & 1u ? AUDIO_BLOCKS : GAME_BLOCKS) * batch;
        unsigned base = i & 1u ? AUDIO_START : 0;
        return (struct request){base + (i / 2) * blocks, blocks};
    }
    /* Visit each slot once, including when a call only uses 5 or 15 blocks. */
    unsigned span = SAMPLE_SECTORS / calls(pattern);
    return (struct request){(i * 13u * span) % SAMPLE_SECTORS, pattern};
}

static inline struct request request_at(unsigned pattern, unsigned i) {
    return batch_request(pattern, 1, i);
}

/* Replay completion intervals in time order, before sorting for percentiles.
 * Start full. Measure worst depletion just before each audio refill. Surplus
 * cannot bank more than a full FIFO. Keep millionths of a byte until the
 * final ceiling. At most 128 intervals of UINT32_MAX us fit in uint64_t. */
static inline uint32_t reserve_bytes(const uint32_t *interval_us, unsigned cycles, unsigned batch) {
    unsigned count = batch_calls(MIXED, batch);
    if (!count || cycles > count / 2 || (cycles && !interval_us)) return UINT32_MAX;
    uint64_t refill = (uint64_t)batch * AUDIO_BLOCKS * 512000000u;
    uint64_t debt = 0, peak = 0;
    for (unsigned i = 0; i < cycles; ++i) {
        debt += (uint64_t)interval_us[i] * AUDIO_BYTES_S;
        if (debt > peak) peak = debt;
        debt = debt > refill ? debt - refill : 0;
    }
    uint64_t bytes = (peak + 999999u) / 1000000u;
    return bytes > UINT32_MAX ? UINT32_MAX : (uint32_t)bytes;
}

/* Compare the full workload before rounding the reported rates. */
static inline bool fits_audio(uint32_t elapsed_us, uint32_t reserve) {
    return elapsed_us && reserve && reserve <= AUDIO_FIFO_BYTES &&
           (uint64_t)elapsed_us * AUDIO_BYTES_S <= (uint64_t)VISITS * AUDIO_BLOCKS * 512000000u;
}

struct candidate { uint32_t worst_us; unsigned passes; bool rejected; };

static inline void score_pass(struct candidate *c, uint32_t elapsed, bool eligible) {
    ++c->passes;
    if (!eligible || !elapsed) c->rejected = true;
    if (elapsed > c->worst_us) c->worst_us = elapsed;
}

/* Require two clean passes. Rank by the slower one, keeping table order on ties. */
static inline unsigned choose_batch(const struct candidate *scores, unsigned count) {
    unsigned best = count;
    for (unsigned i = 0; i < count; ++i) {
        if (scores[i].passes != 2 || scores[i].rejected) continue;
        if (best == count || scores[i].worst_us < scores[best].worst_us) best = i;
    }
    return best;
}

static inline uint32_t kib_s(unsigned blocks, uint64_t us) {
    return (uint32_t)((uint64_t)blocks * 500000u / us);
}

struct latency { uint32_t min, p95, max, over; };

/* Nearest rank, after all timing is over. 'over' counts values strictly
 * above the threshold. The 3 ms reference is a soft work window. */
static inline struct latency summarize(uint32_t *times, unsigned n, uint32_t threshold) {
    unsigned over = 0;
    for (unsigned i = 0; i < n; ++i) {
        uint32_t value = times[i];
        over += value > threshold;
        unsigned j = i;
        while (j && times[j - 1] > value) {
            times[j] = times[j - 1];
            --j;
        }
        times[j] = value;
    }
    return (struct latency){times[0], times[(95 * n - 1) / 100], times[n - 1], over};
}

#endif
