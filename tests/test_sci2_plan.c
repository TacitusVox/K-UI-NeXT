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

int main(void) {
    check(SEQUENTIAL, 1, 2048);
    check(STEP, 32, 2048);
    unsigned sizes[] = {2, 4, 5, 6, 8, 15, 16};
    for (unsigned i = 0; i < sizeof sizes / sizeof sizes[0]; ++i)
        check(sizes[i], 128, sizes[i] * 128);
    check(MIXED, 256, 1792);
    assert(kib_s(2048, 703376) == 1455 && kib_s(1792, 700000) == 1280);
    uint32_t times[128];
    for (unsigned i = 0; i < 128; ++i) times[i] = 3010u - i;
    struct latency s = summarize(times, 128, 3000);
    assert(s.min == 2883 && s.p95 == 3004 && s.max == 3010 && s.over == 10);
    s = summarize(times, 1, 2883);
    assert(s.min == 2883 && s.p95 == s.min && s.max == s.min && !s.over);
    puts("SCI2 workloads and latency statistics passed");
}
