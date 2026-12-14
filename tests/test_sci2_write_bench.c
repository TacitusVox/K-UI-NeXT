/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by Michael Goers (TacitusVox)
 * Test write order, timing and fail-closed handoff on a simulated medium.
 * FatFs allocation and the SD protocol are tested separately.
 */
#include "write_bench.h"
#include "scratch.h"
#include "sample.h"
#include "save.h"
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { CAPACITY = 262144, SAMPLE = 8192, FIRST = 16384, PASSES = 12, SYNC_US = 947 };
static const enum tx_mode order[] = {
    TX_REFERENCE, TX_SERIAL, TX_PIPELINE, TX_PIPELINE, TX_SERIAL, TX_REFERENCE
};
enum fault {
    OK, CREATE, OVERLAP, OUTSIDE, OPEN, RESIZE, GUARD_BEFORE, GUARD_AFTER, WRITE,
    SYNC, SHORT_COUNT, CLOSE, CORRUPT, SOURCE, ZERO_TIME, TOO_FAST, BACKWARD_SYNC, LONG_TIME
};
enum role { ALLOCATE, SEND, CHECK };
static uint8_t disk[SCI2_TX_BLOCKS * 512u];
static char log_text[SCI2_REPORT_BYTES];
static struct {
    enum fault fault;
    enum role role;
    unsigned opens, closes, pass, guards, calls, blocks, checks;
    bool active, synced, removed, faulted;
    uint32_t cookie;
    uint64_t us;
    size_t used;
} s;

static bool inject(enum fault f) {
    if (s.fault != f) return false;
    s.faulted = true;
    return true;
}

static uint64_t capacity(void *ctx) {
    assert(ctx == &s && s.active);
    return CAPACITY - (s.role == SEND && inject(RESIZE));
}

static uint32_t duration(unsigned pass, unsigned call, unsigned n) {
    static const unsigned cost[] = {430, 418, 388};
    return n * (cost[order[(pass - 1) % 6]] + pass) + call * 97 +
           (call % 11 == 0 ? 72000 : 0);
}

static int write_blocks(void *ctx, uint32_t lba, size_t n, const uint8_t *data) {
    assert(ctx == &s && s.role == SEND && s.active && !s.synced && !s.faulted);
    assert(s.guards == 1 && lba >= FIRST && n && (uint64_t)lba + n <= FIRST + SCI2_TX_BLOCKS);
    ++s.calls;
    uint8_t *p = disk + (lba - FIRST) * 512u;
    assert(memcmp(p, data, n * 512u)); /* A stale payload must not pass a later readback. */
    assert(lba == FIRST + s.blocks);
    if (!s.pass) {
        assert(s.calls <= 2 && n == s.calls);
        s.us += 500 * n;
    } else {
        unsigned size = s.pass <= 6 ? 128 : 147, left = SCI2_TX_BLOCKS - s.blocks;
        assert(n == (left < size ? left : size));
        if (s.calls == 3 && inject(WRITE)) return -1;
        uint64_t elapsed = duration(s.pass, s.calls, (unsigned)n);
        if (s.calls == 2) {
            if (inject(ZERO_TIME)) elapsed = 0;
            if (inject(TOO_FAST)) elapsed = n * 327;
            if (inject(LONG_TIME)) elapsed = UINT64_C(1) << 32;
        }
        s.us += elapsed;
    }
    s.blocks += (unsigned)n;
    if (s.pass == 1 && s.blocks == SCI2_TX_BLOCKS && inject(SOURCE)) {
        /* Simulate an external change to the RAM source before the device copies it.
         * Comparing the written bytes against the same RAM would miss this. */
        ((uint8_t *)data)[n * 512u - 1] ^= 1;
    }
    memcpy(p, data, n * 512u);
    return 0;
}

static int sync_disk(void *ctx) {
    assert(ctx == &s && s.active && s.role == SEND && !s.synced);
    assert(s.blocks == (s.pass ? SCI2_TX_BLOCKS : 3));
    s.synced = true;
    if (inject(BACKWARD_SYNC)) --s.us;
    else s.us += SYNC_US;
    return inject(SYNC) ? -1 : 0;
}

static const char *open_media(enum tx_mode mode, struct kui_media_ops *m) {
    assert(!s.active && !s.removed);
    /* A block counter discrepancy alone still permits a read-only check. */
    if (s.faulted) assert(s.fault == SHORT_COUNT && s.role == CHECK);
    enum tx_mode expected = s.pass ? order[(s.pass - 1) % 6] : TX_PIPELINE;
    assert(mode == (s.role == SEND ? expected : TX_REFERENCE));
    if (s.role == SEND && inject(OPEN)) return "no port";
    *m = (struct kui_media_ops){.ctx = &s, .blocks = capacity, .write = write_blocks,
                               .sync = sync_disk};
    s.active = true;
    ++s.opens;
    s.calls = s.blocks = s.guards = 0;
    s.synced = false;
    s.us += 100000; /* Lease, guards and verification must stay outside timing. */
    return NULL;
}

static const char *close_media(struct tx_counts *out) {
    assert(s.active);
    s.active = false;
    ++s.closes;
    if (out) *out = (struct tx_counts){s.blocks, s.blocks * 7};
    if (s.role == SEND) {
        if (!s.faulted) assert(s.synced && s.guards == 2);
        if (inject(CLOSE)) return "quarantined";
        if (inject(SHORT_COUNT)) {
            assert(out && out->blocks);
            --out->blocks;
        }
        s.role = CHECK;
    } else {
        if (s.role == CHECK) ++s.pass;
        s.role = SEND;
    }
    return NULL;
}

void sci2_scratch_seed(const struct sci2_scratch *file, uint8_t *payload) {
    for (size_t i = 0; i < sizeof disk; ++i)
        payload[i] = (uint8_t)(file->cookie + i + (i >> 9));
}

const char *sci2_scratch_create(const struct kui_media_ops *m, struct sci2_scratch *file,
                                uint32_t cookie) {
    assert(m->ctx == &s && s.active && s.role == ALLOCATE);
    if (inject(CREATE)) return "no space";
    s.cookie = cookie;
    *file = (struct sci2_scratch){
        .first = FIRST, .cookie = cookie, .path = "0:/KUI/SCI2/TX0001.BIN", .id = 1,
        .capacity = CAPACITY, .volume_start = 2048, .volume_count = CAPACITY - 2048
    };
    if (inject(OVERLAP)) file->first = SAMPLE - SCI2_TX_BLOCKS + 1;
    if (inject(OUTSIDE)) file->first = UINT32_MAX - 10;
    sci2_scratch_seed(file, disk);
    return NULL;
}

const char *sci2_scratch_guards(const struct kui_media_ops *m, const struct sci2_scratch *file) {
    assert(m->ctx == &s && s.active && s.role == SEND && file->first == FIRST);
    assert(file->cookie == s.cookie && s.guards == (unsigned)s.synced);
    ++s.guards;
    s.us += 250000;
    return inject(s.synced ? GUARD_AFTER : GUARD_BEFORE) ? "bad sentinel" : NULL;
}

const char *sci2_scratch_verify(const struct kui_media_ops *m, const struct sci2_scratch *file,
                                const uint8_t *expected, bool remove) {
    assert(m->ctx == &s && s.active && s.role == CHECK && file->first == FIRST);
    assert(file->cookie == s.cookie && remove == (s.pass == PASSES));
    if (s.pass && inject(CORRUPT)) disk[sizeof disk - 1] ^= 1;
    assert(expected && s.checks == s.pass);
    if (memcmp(disk, expected, sizeof disk)) {
        assert(s.fault == CORRUPT);
        return "mismatch";
    }
    ++s.checks;
    s.removed = remove;
    s.us += 1800000;
    return NULL;
}

static uint64_t now_us(void) { return s.us; }

static void line(unsigned row, const char *fmt, ...) {
    char display[49];
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(display, sizeof display, fmt, args);
    va_end(args);
    assert(row < 18 && n > 0 && (size_t)n < sizeof display);
}

static void record(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(log_text + s.used, sizeof log_text - s.used, fmt, args);
    va_end(args);
    assert(n > 0 && (size_t)n < sizeof log_text - s.used);
    s.used += (size_t)n;
}

static int compare_time(const void *a, const void *b) {
    unsigned x = *(const unsigned *)a, y = *(const unsigned *)b;
    return (x > y) - (x < y);
}

/* Recompute every reported row, including the shorter final 147-block request.
 * The synthetic timer charges setup and verification separately, outside TX. */
static void check_report(void) {
    unsigned pass = 0, groups = 0, totals[TX_MODES] = {0};
    for (char *p = strtok(log_text, "\r\n"); p; p = strtok(NULL, "\r\n")) {
        unsigned size, rates[TX_MODES];
        if (sscanf(p, "Pooled %u blocks %*s %u %*s %u %*s %u", &size, &rates[0],
                   &rates[1], &rates[2]) == 4) {
            assert(size == (groups ? 147u : 128u) && pass == 6 * (groups + 1));
            for (unsigned i = 0; i < TX_MODES; ++i) {
                assert(totals[i] && rates[i] == 4096000000u / totals[i]);
                totals[i] = 0;
            }
            ++groups;
            continue;
        }
        unsigned id, calls, blocks, elapsed, sync, rate, min, p95, max, over, tx, busy;
        if (sscanf(p, "%u %*s %u %u %u %u %u %u %u %u %u %u %u %u", &id, &size, &calls,
                   &blocks, &elapsed, &sync, &rate, &min, &p95, &max, &over, &tx, &busy) != 13)
            continue;
        ++pass;
        assert(id == pass && size == (pass <= 6 ? 128u : 147u));
        assert(blocks == SCI2_TX_BLOCKS && tx == blocks && busy == blocks * 7);
        assert(calls == (pass <= 6 ? 32u : 28u));
        unsigned times[32], total = SYNC_US, late = 0;
        for (unsigned i = 0; i < calls; ++i) {
            unsigned n = i + 1 == calls ? blocks - i * size : size;
            times[i] = duration(pass, i + 1, n);
            total += times[i];
            late += times[i] > 100000;
        }
        qsort(times, calls, sizeof times[0], compare_time);
        assert(sync == SYNC_US && elapsed == total && rate == 2048000000u / total);
        assert(min == times[0] && p95 == times[calls - 2] && max == times[calls - 1]);
        assert(over == late);
        totals[order[(pass - 1) % 6]] += total;
    }
    assert(groups == 2 && pass == PASSES);
}

static const struct tx_bench ops = {open_media, close_media, now_us, line, record};

static void run(enum fault f) {
    memset(&s, 0, sizeof s);
    s.fault = f;
    s.us = UINT32_MAX - 3500000u;
    bool quarantined = false;
    const char *err = sci2_write_bench(&ops, SAMPLE, CAPACITY, &quarantined);
    assert(!s.active && s.opens == s.closes && s.removed == (f == OK));
    if (f == OK) {
        assert(!err && !quarantined && s.checks == PASSES + 1 && s.opens == 27);
        check_report();
    } else {
        assert(err && *err && s.faulted);
        if (f != SHORT_COUNT) assert(quarantined);
    }
}

int main(void) {
    bool quarantined = true;
    assert(sci2_write_bench(&ops, SAMPLE, CAPACITY, &quarantined));
    quarantined = false;
    assert(sci2_write_bench(&ops, SAMPLE, UINT64_C(1) << 32, &quarantined));
    assert(sci2_write_bench(&ops, CAPACITY - 2, CAPACITY, &quarantined));
    assert(!s.opens);
    for (enum fault f = OK; f <= LONG_TIME; ++f) run(f);
    puts("SCI2 write benchmark order, timing, verification and fault handling passed");
}
