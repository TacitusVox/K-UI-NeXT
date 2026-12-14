/* SPDX-License-Identifier: GPL-3.0-only */
#include "plan.h"
#include <assert.h>
#include <stdio.h>

static void check(unsigned pattern, unsigned count, unsigned total) {
    bool used[SAMPLE_SECTORS] = {0};
    unsigned blocks = 0;
    assert(calls(pattern) == count);
    for (unsigned i = 0; i < count; ++i) {
        struct request r = request_at(pattern, i);
        if (pattern != MIXED) {
            struct request single = batch_request(pattern, 4, i);
            assert(batch_calls(pattern, 4) == count);
            assert(single.offset == r.offset && single.blocks == r.blocks);
        }
        if (!pattern) {
            assert(r.blocks == (i % 2 ? 2u : 12u));
            assert(r.offset == (i % 2 ? 1792u + i - 1u : 6u * i));
        } else {
            assert(r.blocks == pattern);
            assert(r.offset == ((i * 13u) % count) * (2048u / count));
        }
        assert(r.offset + r.blocks <= SAMPLE_SECTORS);
        for (unsigned j = 0; j < r.blocks; ++j) {
            assert(!used[r.offset + j]);
            used[r.offset + j] = true;
        }
        blocks += r.blocks;
    }
    assert(blocks == total);
}

static void check_batch(unsigned batch) {
    unsigned count = batch_calls(MIXED, batch);
    unsigned game = 0, audio = 1792;
    assert(count == 256 / batch);
    for (unsigned i = 0; i < count; i += 2) {
        struct request g = batch_request(MIXED, batch, i);
        struct request a = batch_request(MIXED, batch, i + 1);
        assert(g.offset == game && g.blocks == 12 * batch);
        assert(a.offset == audio && a.blocks == 2 * batch);
        game += g.blocks;
        audio += a.blocks;
    }
    assert(game == 1536 && audio == 2048);
    assert(!batch_request(MIXED, batch, count).blocks);
    assert(!batch_request(MIXED, batch, UINT32_MAX).blocks);

    uint32_t times[VISITS];
    unsigned cycles = count / 2;
    for (unsigned i = 0; i < cycles; ++i) times[i] = 5805 * batch;
    /* Slightly too slow. Rounding each interval would magnify the deficit. */
    assert(reserve_bytes(times, cycles, batch) == 1024 * batch + 1);
    for (unsigned i = 0; i < cycles; ++i) --times[i];
    assert(reserve_bytes(times, cycles, batch) == 1024 * batch);
    assert(reserve_bytes(times, cycles + 1, batch) == UINT32_MAX);
}

static void check_reserve(void) {
    uint32_t spaced[] = {10000, 1000, 10000}, adjacent[] = {10000, 10000, 1000};
    assert(reserve_bytes(spaced, 3, 1) == 1764);
    assert(reserve_bytes(adjacent, 3, 1) == 2504);
    assert(reserve_bytes(NULL, 0, 1) == 0);
    assert(reserve_bytes(NULL, 1, 1) == UINT32_MAX);
    unsigned invalid[] = {0, 3, 5, UINT32_MAX};
    for (unsigned i = 0; i < sizeof invalid / sizeof *invalid; ++i) {
        assert(!batch_calls(MIXED, invalid[i]));
        assert(!batch_request(MIXED, invalid[i], 0).blocks);
        assert(reserve_bytes(spaced, 3, invalid[i]) == UINT32_MAX);
    }
    uint32_t gap = 46439;
    assert(reserve_bytes(&gap, 1, 4) == AUDIO_FIFO_BYTES);
    ++gap;
    assert(reserve_bytes(&gap, 1, 4) == AUDIO_FIFO_BYTES + 1);
    /* Six long intervals with five refills straddle the uint32 limit. */
    uint32_t large[] = {UINT32_MAX, UINT32_MAX, UINT32_MAX, UINT32_MAX, UINT32_MAX, 2873079704u};
    assert(reserve_bytes(large, 6, 1) == UINT32_MAX - 1);
    large[5] += 11;
    assert(reserve_bytes(large, 6, 1) == UINT32_MAX);
}

static void check_selection(void) {
    assert(fits_audio(743038, 8192));
    assert(!fits_audio(743039, 8192));
    assert(!fits_audio(740000, 8193));
    assert(!fits_audio(0, 1) && !fits_audio(1, 0));
    assert(!fits_audio(UINT32_MAX, 1));
    struct candidate c[4] = {0};
    score_pass(&c[0], 710000, true);
    score_pass(&c[1], 690000, false);
    score_pass(&c[1], 680000, true);
    assert(choose_batch(c, 4) == 4);
    score_pass(&c[0], 730000, true);
    assert(choose_batch(c, 4) == 0);
    score_pass(&c[2], 725000, true);
    score_pass(&c[2], 725000, true);
    score_pass(&c[3], 725000, true);
    score_pass(&c[3], 700000, true);
    assert(choose_batch(c, 4) == 2);
}

int main(void) {
    check(SEQUENTIAL, 1, 2048);
    check(STEP, 32, 2048);
    unsigned sizes[] = {2, 4, 5, 6, 8, 15, 16};
    for (unsigned i = 0; i < sizeof sizes / sizeof sizes[0]; ++i)
        check(sizes[i], 128, sizes[i] * 128);
    check(MIXED, 256, 1792);
    check_batch(1);
    check_batch(2);
    check_batch(4);
    check_reserve();
    check_selection();
    assert(kib_s(2048, 703376) == 1455 && kib_s(1792, 700000) == 1280);
    uint32_t times[128];
    for (unsigned i = 0; i < 128; ++i) times[i] = 3010u - i;
    struct latency s = summarize(times, 128, 3000);
    assert(s.min == 2883 && s.p95 == 3004 && s.max == 3010 && s.over == 10);
    s = summarize(times, 1, 2883);
    assert(s.min == 2883 && s.p95 == s.min && s.max == s.min && !s.over);
    puts("SCI2 workloads, batched reads, audio reserve and latency statistics passed");
}
