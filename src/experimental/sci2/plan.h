/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2. The same read schedule drives the console and host checks.
 */
#ifndef KUI_SCI2_PLAN_H
#define KUI_SCI2_PLAN_H

#include "sample.h"

enum { MIXED = 0, STEP = 64, SEQUENTIAL = SAMPLE_SECTORS, VISITS = 128,
       GAME_BLOCKS = 12, AUDIO_BLOCKS = 2, AUDIO_START = SAMPLE_SECTORS - VISITS * AUDIO_BLOCKS,
       AUDIO_BYTES_S = 2352 * 75, WINDOW_US = 3000 };
_Static_assert(VISITS * GAME_BLOCKS <= AUDIO_START, "Keep the two streams disjoint");

struct request { uint32_t offset, blocks; };

/* A normal pattern specifies blocks per call. Zero means alternating streams. */
static inline unsigned calls(unsigned pattern) {
    if (pattern == MIXED) return VISITS * 2;
    if (pattern == SEQUENTIAL || pattern == STEP) return SAMPLE_SECTORS / pattern;
    return VISITS;
}

static inline struct request request_at(unsigned pattern, unsigned i) {
    if (pattern == MIXED) {
        if (i & 1u) return (struct request){AUDIO_START + (i / 2) * AUDIO_BLOCKS, AUDIO_BLOCKS};
        return (struct request){(i / 2) * GAME_BLOCKS, GAME_BLOCKS};
    }
    /* Visit each slot once, including when a call only uses 5 or 15 blocks. */
    unsigned span = SAMPLE_SECTORS / calls(pattern);
    return (struct request){(i * 13u * span) % SAMPLE_SECTORS, pattern};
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
