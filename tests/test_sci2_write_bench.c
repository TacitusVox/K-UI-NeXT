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

enum { CAPACITY = 262144, SAMPLE = 8192, FIRST = 16384, PASSES = 16, SYNC_US = 947,
       MAX_CALLS = 28 };
static const struct {
    const char *name;
    unsigned request, calls;
    bool stage, profile;
} variant[TX_MODES] = {
    [TX_POLL]           = {"Poll",    147, 28, false, false},
    [TX_STAGE]          = {"Stage",   147, 28, true,  false},
    [TX_SPLIT]          = {"Split",   256, 17, false, false},
    [TX_SHIFT]          = {"Shift",   256, 17, false, false},
    [TX_WIDE]           = {"Wide",    256, 16, false, false},
    [TX_WIDE_S]         = {"WideS",   256, 16, true,  false},
    [TX_PROFILE_POLL]   = {"P-Poll",  147, 28, false, true},
    [TX_PROFILE_STAGE]  = {"P-Stage", 147, 28, true,  true},
    [TX_PROFILE_SPLIT]  = {"P-Split", 256, 17, false, true},
    [TX_PROFILE_SHIFT]  = {"P-Shift", 256, 17, false, true},
    [TX_PROFILE_WIDE]   = {"P-Wide",  256, 16, false, true},
    [TX_PROFILE_WIDE_S] = {"P-WideS", 256, 16, true,  true}
};

/* Elapsed microseconds, including sync, in the two mirrored rounds and
 * rematch. 1462857 us is just above 1400 KiB/s, 1462858 just below. */
static const struct scenario {
    enum tx_mode winner, profile;
    unsigned us[14];
    bool poll_above, winner_above, faster;
} trials[] = {
    /* Poll beats every challenger. A five-way tie picks Stage. */
    {TX_STAGE, TX_PROFILE_STAGE,
     {1450000, 1462857, 1462857, 1462857, 1462857, 1462857,
      1462857, 1462857, 1462857, 1462857, 1462857, 1450000,
      1450000, 1462858}, true, false, false},
    /* One fast Stage visit, but Split beats Shift by one microsecond pooled. */
    {TX_SPLIT, TX_PROFILE_SPLIT,
     {1499000, 1420000, 1462857, 1462857, 1480000, 1480000,
      1480000, 1480000, 1462858, 1462857, 1510000, 1497000,
      1495000, 1462857}, false, true, true},
    /* A single slow visit rules out a sweep despite a good pooled rate. */
    {TX_SHIFT, TX_PROFILE_SHIFT,
     {1462858, 1480000, 1490000, 1459999, 1470000, 1480000,
      1480000, 1470000, 1462858, 1490000, 1480000, 1462856,
      1462857, 1462856}, false, false, false},
    /* A pair total can exceed UINT32_MAX. A tied rematch is not a win. */
    {TX_WIDE, TX_PROFILE_WIDE,
     {1500000, 1480000, 2148000000u, 1480000, 1440000, 1450000,
      1450000, 1440000, 1490000, 2148000000u, 1480000, 1500000,
      1450000, 1450000}, false, true, false},
    /* WideS is still faster on the rematch but misses the target. */
    {TX_WIDE_S, TX_PROFILE_WIDE_S,
     {1500000, 1510000, 1490000, 1480000, 1470000, 1462857,
      1462857, 1470000, 1480000, 1490000, 1510000, 1500000,
      1470000, 1462858}, false, false, true}
};
enum fault {
    OK, CREATE, OVERLAP, OUTSIDE, OPEN, RESIZE, GUARD_BEFORE, GUARD_AFTER, WRITE,
    SYNC, SHORT_COUNT, CLOSE, CORRUPT, SOURCE, ZERO_TIME, TOO_FAST, BACKWARD_SYNC, LONG_TIME,
    UNEXPECTED_STAGE, EXTRA_STAGE, SHORT_POLL, EXTRA_POLL,
    BAD_POLLS, ZERO_PEAK, BAD_PEAK, EXCESS_WAIT, EXCESS_SLOW_CALLS, EXCESS_SLOW_US
};
enum role { ALLOCATE, SEND, CHECK };
static uint8_t disk[SCI2_TX_BLOCKS * 512u];
static char log_text[SCI2_REPORT_BYTES];
static struct {
    enum fault fault;
    const struct scenario *trial;
    enum role role;
    unsigned opens, closes, pass, guards, calls, blocks, checks;
    bool active, synced, removed, faulted;
    uint32_t cookie, first;
    uint64_t us;
    size_t used;
    char screen[18][49];
} s;

/* Smoke test first. Only the challenger rematch and its profile depend on
 * the original twelve passes. */
static enum tx_mode expected_mode(unsigned pass) {
    static const enum tx_mode order[] = {
        TX_STAGE, TX_POLL, TX_STAGE, TX_SPLIT, TX_SHIFT, TX_WIDE, TX_WIDE_S,
        TX_WIDE_S, TX_WIDE, TX_SHIFT, TX_SPLIT, TX_STAGE, TX_POLL, TX_POLL
    };
    if (pass == 14) return s.trial->winner;
    if (pass == 15) return TX_PROFILE_POLL;
    if (pass == 16) return s.trial->profile;
    return order[pass];
}

/* One-based request index. Split and Shift differ only in the placement of
 * the second half-size request, so the full writes start 128 blocks apart. */
static unsigned request_size(enum tx_mode mode, unsigned call) {
    assert(call && call <= variant[mode].calls);
    if (mode == TX_SPLIT || mode == TX_PROFILE_SPLIT) return call <= 2 ? 128 : 256;
    if (mode == TX_SHIFT || mode == TX_PROFILE_SHIFT) return call == 1 || call == 17 ? 128 : 256;
    if (variant[mode].request == 147) return call == 28 ? 127 : 147;
    return 256;
}

/* Immediate ready on the first Stage run. All later staged runs, including
 * the shorter command tests, preload every eligible frame. */
static unsigned staged(unsigned pass, unsigned blocks, unsigned calls) {
    if (!variant[expected_mode(pass)].stage || pass == 2 || blocks < calls) return 0;
    return blocks - calls;
}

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
    /* Keep calls above wire time. Concentrate the remaining delay on one
     * request to exercise tail latencies. Profiles reverse the first result. */
    unsigned total = pass == 15 ? 1430000 : pass == 16 ? 1510000 : s.trial->us[pass - 1];
    unsigned calls = variant[expected_mode(pass)].calls;
    unsigned base = 340 * SCI2_TX_BLOCKS + 12 * calls * (calls + 1) / 2 + SYNC_US;
    assert(total >= base);
    return 340 * n + call * 12 + (call == 9 ? total - base : 0);
}

static int write_blocks(void *ctx, uint32_t lba, size_t n, const uint8_t *data) {
    assert(ctx == &s && s.role == SEND && s.active && !s.synced && !s.faulted);
    assert(s.guards == 1 && lba >= s.first && n && (uint64_t)lba + n <= s.first + SCI2_TX_BLOCKS);
    ++s.calls;
    uint8_t *p = disk + (lba - s.first) * 512u;
    assert(memcmp(p, data, n * 512u)); /* A stale payload must not pass a later readback. */
    assert(lba == s.first + s.blocks);
    if (!s.pass) {
        assert(s.calls <= 2 && n == s.calls);
        s.us += 500 * n;
    } else {
        assert(n == request_size(expected_mode(s.pass), s.calls));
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
    assert(s.calls == (s.pass ? variant[expected_mode(s.pass)].calls : 2));
    s.synced = true;
    if (inject(BACKWARD_SYNC)) --s.us;
    else s.us += SYNC_US;
    return inject(SYNC) ? -1 : 0;
}

static const char *open_media(enum tx_mode mode, struct kui_media_ops *m) {
    assert(!s.active && !s.removed);
    /* A counter discrepancy alone still permits a read-only check. */
    if (s.faulted) assert((s.fault == SHORT_COUNT || s.fault >= UNEXPECTED_STAGE) && s.role == CHECK);
    assert(s.pass <= PASSES && mode == (s.role == SEND ? expected_mode(s.pass) : TX_REFERENCE));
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
    assert(s.active && out);
    s.active = false;
    ++s.closes;
    *out = (struct tx_counts){.blocks = s.blocks, .busy_bytes = s.blocks * 7};
    if (s.role == SEND) {
        if (!s.faulted) assert(s.synced && s.guards == 2);
        enum tx_mode mode = expected_mode(s.pass);
        out->staged_frames = staged(s.pass, s.blocks, s.calls);
        out->poll_calls = s.blocks;
        if (s.pass == 1 && inject(UNEXPECTED_STAGE)) ++out->staged_frames;
        if (s.pass == 6 && inject(EXTRA_STAGE)) ++out->staged_frames;
        if (s.pass == 1 && inject(EXTRA_POLL)) ++out->poll_calls;
        if (s.pass == 2 && inject(SHORT_POLL)) --out->poll_calls;
        if (variant[mode].profile) {
            out->ready_calls = s.blocks + 3 * s.calls;
            out->ready_us = s.blocks * s.pass;
            out->max_ready_us = 2000 + s.pass;
            out->slow_calls = s.pass;
            out->slow_us = 1400 * s.pass;
            if (inject(BAD_POLLS)) --out->ready_calls;
            if (inject(ZERO_PEAK)) out->max_ready_us = 0;
            if (inject(BAD_PEAK)) out->max_ready_us = out->ready_us + 1;
            if (inject(EXCESS_WAIT)) out->ready_us = UINT32_MAX;
            if (inject(EXCESS_SLOW_CALLS)) out->slow_calls = out->ready_calls + 1;
            if (inject(EXCESS_SLOW_US)) out->slow_us = out->ready_us + 1;
        }
        if (inject(CLOSE)) return "quarantined";
        if (inject(SHORT_COUNT)) {
            assert(out->blocks);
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
        .first = s.first, .cookie = cookie, .path = "0:/KUI/SCI2/TX0001.BIN", .id = 1,
        .capacity = CAPACITY, .volume_start = 2048, .volume_count = CAPACITY - 2048
    };
    if (inject(OVERLAP)) file->first = SAMPLE - SCI2_TX_BLOCKS + 1;
    if (inject(OUTSIDE)) file->first = UINT32_MAX - 10;
    sci2_scratch_seed(file, disk);
    return NULL;
}

const char *sci2_scratch_guards(const struct kui_media_ops *m, const struct sci2_scratch *file) {
    assert(m->ctx == &s && s.active && s.role == SEND && file->first == s.first);
    assert(file->cookie == s.cookie && s.guards == (unsigned)s.synced);
    ++s.guards;
    s.us += 250000;
    return inject(s.synced ? GUARD_AFTER : GUARD_BEFORE) ? "bad sentinel" : NULL;
}

const char *sci2_scratch_verify(const struct kui_media_ops *m, const struct sci2_scratch *file,
                                const uint8_t *expected, bool remove) {
    assert(m->ctx == &s && s.active && s.role == CHECK && file->first == s.first);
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
    assert(row < 18);
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(s.screen[row], sizeof s.screen[row], fmt, args);
    va_end(args);
    assert(n > 0 && (size_t)n < sizeof s.screen[row]);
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
    const struct scenario *t = s.trial;
    const char *name_winner = variant[t->winner].name;
    for (enum tx_mode mode = TX_POLL; mode <= TX_WIDE_S; ++mode) {
        char shown[16];
        assert(sscanf(s.screen[4 + mode], "%15s", shown) == 1);
        assert(!strcmp(shown, variant[mode].name));
    }
    assert(strstr(s.screen[11], "Rematch") && strstr(s.screen[12], "Above 1400"));
    assert(strstr(s.screen[13], "faster than Poll"));
    char summary[128];
    snprintf(summary, sizeof summary, "Rematch Poll %u us %s %u us\r\n",
             t->us[12], name_winner, t->us[13]);
    assert(strstr(log_text, summary));
    snprintf(summary, sizeof summary, "Above 1400 all three: Poll %s %s %s\r\n",
             t->poll_above ? "yes" : "no", name_winner, t->winner_above ? "yes" : "no");
    assert(strstr(log_text, summary));
    snprintf(summary, sizeof summary, "Faster than Poll all three: %s %s\r\n",
             name_winner, t->faster ? "yes" : "no");
    assert(strstr(log_text, summary));

    snprintf(summary, sizeof summary, "Full request start LBA mod 256: Split/Wide %u Shift %u.",
             s.first % 256, (s.first + 128) % 256);
    assert(strstr(log_text, summary));

    unsigned pass = 0, pooled = 0, profiles = 0;
    char *trace = NULL;
    uint64_t totals[TX_MODES] = {0};
    for (char *p = strtok(log_text, "\r\n"); p; p = strtok(NULL, "\r\n")) {
        unsigned size, rate;
        char name[16];
        if (!strncmp(p, "Requests_us ", 12)) {
            char *end;
            assert(!trace && strtoul(p + 12, &end, 10) == pass + 1);
            trace = end;
            continue;
        }
        unsigned slow_calls, slow_us;
        if (sscanf(p, "Waits >=1ms %15s count %u total_us %u", name, &slow_calls, &slow_us) == 3) {
            assert(pass == 15 + profiles && !strcmp(name, variant[expected_mode(pass)].name));
            assert(slow_calls == pass && slow_us == 1400 * pass);
            ++profiles;
            continue;
        }
        if (sscanf(p, "Pooled %u blocks %15s %u KiB/s", &size, name, &rate) == 3) {
            assert(pass == PASSES && pooled < 6);
            enum tx_mode mode = expected_mode(++pooled);
            assert(!strcmp(name, variant[mode].name) && totals[mode]);
            assert(size == variant[mode].request);
            assert(rate == 4096000000u / totals[mode]);
            continue;
        }
        unsigned id, calls, blocks, elapsed, sync, min, p95, max, over, tx, busy;
        unsigned preloads, poll_calls, ready, peak, polls;
        if (sscanf(p, "%u %15s %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u",
                   &id, name, &size, &calls, &blocks, &elapsed, &sync, &rate, &min, &p95, &max,
                   &over, &tx, &busy, &preloads, &poll_calls, &ready, &peak, &polls) != 19)
            continue;
        ++pass;
        assert(pass <= PASSES && id == pass);
        enum tx_mode mode = expected_mode(pass);
        assert(!strcmp(name, variant[mode].name));
        assert(size == variant[mode].request && calls == variant[mode].calls);
        assert(blocks == SCI2_TX_BLOCKS && tx == blocks && busy == blocks * 7);
        assert(preloads == staged(pass, blocks, calls));
        assert(poll_calls == blocks);
        if (variant[mode].profile)
            assert(polls == blocks + 3 * calls && ready == blocks * pass && peak == 2000 + pass);
        else assert(!polls && !ready && !peak);
        unsigned times[MAX_CALLS], total = SYNC_US, late = 0;
        for (unsigned i = 0; i < calls; ++i) {
            unsigned n = request_size(mode, i + 1);
            times[i] = duration(pass, i + 1, n);
            assert(trace && *trace == ' ' && strtoul(trace, &trace, 10) == times[i]);
            total += times[i];
            late += times[i] > 100000;
        }
        assert(!*trace);
        trace = NULL;
        qsort(times, calls, sizeof times[0], compare_time);
        assert(sync == SYNC_US && elapsed == total && rate == 2048000000u / total);
        assert(min == times[0] && p95 == times[(95 * calls + 99) / 100 - 1] && max == times[calls - 1]);
        assert(over == late);
        if (pass <= 12) totals[mode] += total;
    }
    assert(pooled == 6 && pass == PASSES && profiles == 2 && !trace);
}

static const struct tx_bench ops = {open_media, close_media, now_us, line, record};

static void run(enum fault f, const struct scenario *trial) {
    memset(&s, 0, sizeof s);
    s.fault = f;
    s.trial = trial;
    /* An arbitrary start also exercises the Shift residue wrapping at 256. */
    s.first = FIRST + (trial->winner == TX_SHIFT ? 173u : 0u);
    s.us = UINT32_MAX - 3500000u;
    bool quarantined = false;
    const char *err = sci2_write_bench(&ops, SAMPLE, CAPACITY, &quarantined);
    assert(!s.active && s.opens == s.closes && s.removed == (f == OK));
    if (f == OK) {
        assert(!err && !quarantined && s.checks == PASSES + 1 && s.opens == 2 * PASSES + 3);
        check_report();
    } else {
        assert(err && *err && s.faulted);
        if (f >= BAD_POLLS) {
            assert(!strcmp(err, "Check ready timing") && !quarantined && s.checks == 16);
            assert(!strstr(log_text, "Pooled "));
        } else if (f >= UNEXPECTED_STAGE) {
            assert(!strcmp(err, "TX callback count mismatch") && !quarantined);
            assert(!strstr(log_text, "Pooled "));
        } else if (f != SHORT_COUNT) assert(quarantined);
    }
}

int main(void) {
    bool quarantined = true;
    assert(sci2_write_bench(&ops, SAMPLE, CAPACITY, &quarantined));
    quarantined = false;
    assert(sci2_write_bench(&ops, SAMPLE, UINT64_C(1) << 32, &quarantined));
    assert(sci2_write_bench(&ops, CAPACITY - 2, CAPACITY, &quarantined));
    assert(!s.opens);
    for (unsigned i = 0; i < sizeof trials / sizeof trials[0]; ++i) run(OK, &trials[i]);
    for (enum fault f = CREATE; f <= EXCESS_SLOW_US; ++f) run(f, &trials[0]);
    puts("SCI2 Poll, DMA staging, alignment, rematch, 1400 KiB/s and fault checks passed");
}
