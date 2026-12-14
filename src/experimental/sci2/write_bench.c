/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by Michael Goers (TacitusVox)
 * Timed writes target only the interior of a new, verified file. No
 * experimental command can allocate, delete or update filesystem metadata.
 */
#include "write_bench.h"
#include "scratch.h"
#include "plan.h"

/* One 32-sector raw ripper chunk. Mirror the scored order to balance
 * first/last placement. Keep clock probes out of every scored pass. */
enum { RIP = 147, CALLS = (SCI2_TX_BLOCKS + RIP - 1) / RIP };
_Static_assert(RIP * 512 == 32 * 2352, "Ripper request size");
static const char *const names[TX_MODES] = {
    "K-UI", "Hold", "Poll", "Reply", "Both", "P-Hold", "P-Poll", "P-Reply", "P-Both"
};
static const enum tx_mode order[] = {
    TX_HOLD, TX_POLL, TX_REPLY, TX_BOTH,
    TX_BOTH, TX_REPLY, TX_POLL, TX_HOLD
};
enum { SCORED = sizeof order / sizeof order[0], PASSES = SCORED + 4, TARGET = 1400 };
static _Alignas(32) uint32_t payload[SCI2_TX_BLOCKS * 128];

struct run {
    const struct tx_bench *ops;
    struct sci2_scratch file;
    uint64_t capacity;
    uint32_t sample;
    bool *quarantined;
};

struct measurement {
    uint32_t elapsed, sync, calls;
    struct latency latency;
    struct tx_counts tx;
};

/* Fail closed. In particular, don't reopen a suspect card to save a TXT. */
static const char *stop(struct run *r, const char *err) {
    *r->quarantined = true;
    return err;
}

static const char *finish(struct run *r, struct tx_counts *counts, const char *err) {
    const char *closed = r->ops->close(counts);
    return closed ? stop(r, closed) : err;
}

/* The sample and the two bounding sectors must stay outside the write range.
 * Check in 64 bits before forming any 32-bit device address. */
static bool safe_range(const struct run *r) {
    uint64_t start = r->file.first, end = start + SCI2_TX_BLOCKS;
    uint64_t sample_end = (uint64_t)r->sample + SAMPLE_SECTORS;
    return start > 1 && end < r->capacity && end <= UINT32_MAX &&
           (sample_end <= start - 1 || end < r->sample);
}

static const char *file_access(struct run *r, bool create, bool remove) {
    struct kui_media_ops media;
    struct tx_counts ignored = {0};
    const char *err = r->ops->open(TX_REFERENCE, &media);
    if (err) return stop(r, err);
    if (media.blocks(media.ctx) != r->capacity) {
        err = "Card capacity changed";
    } else if (create) {
        uint32_t cookie = ((uint32_t)r->ops->now_us() ^ r->sample) | 1u;
        err = sci2_scratch_create(&media, &r->file, cookie);
        if (!err && !safe_range(r)) err = "Scratch range conflict";
    } else {
        err = sci2_scratch_verify(&media, &r->file, (const uint8_t *)payload, remove);
    }
    return finish(r, &ignored, err ? stop(r, err) : NULL);
}

/* Change every sector on every pass. Regenerate the words after the write
 * to catch a changed source buffer even if the on-card bytes match it. */
static bool pattern(unsigned pass, uint32_t blocks, bool fill) {
    uint32_t x = 0x9e3779b1u * (pass + 1u);
    for (uint32_t j = 0; j < blocks * 128u; ++j) {
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        if (fill) payload[j] = x;
        else if (payload[j] != x) return false;
    }
    return true;
}

/* The smoke pass checks CMD24 and a two-sector CMD25. Long runs issue
 * identical raw requests in every mode, including the last short one. */
static const char *transfer(struct run *r, const struct kui_media_ops *media,
                            unsigned chunk, struct measurement *m) {
    uint32_t samples[CALLS];
    uint32_t total = chunk ? SCI2_TX_BLOCKS : 3;
    uint64_t begin = r->ops->now_us(), last = begin;
    for (uint32_t offset = 0; offset < total;) {
        uint32_t n = chunk ? chunk : (offset ? 2 : 1);
        if (n > total - offset) n = total - offset;
        if (m->calls >= CALLS || !n || n > SCI2_TX_BLOCKS - offset)
            return stop(r, "Invalid write schedule");
        if (media->write(media->ctx, r->file.first + offset, n,
                         (const uint8_t *)payload + offset * 512u))
            return stop(r, "Write failed");
        uint64_t now = r->ops->now_us();
        if (now < last || now - last < n * 8192u / 25u || now - begin > UINT32_MAX)
            return stop(r, "Check TMU2 timing");
        samples[m->calls++] = (uint32_t)(now - last);
        last = now;
        offset += n;
    }
    if (media->sync(media->ctx)) return stop(r, "Write sync failed");
    uint64_t end = r->ops->now_us();
    if (end < last || end - begin > UINT32_MAX) return stop(r, "Check sync timing");
    m->elapsed = (uint32_t)(end - begin);
    m->sync = (uint32_t)(end - last);
    m->latency = summarize(samples, m->calls, 100000u);
    return NULL;
}

static const char *pass(struct run *r, unsigned number, enum tx_mode mode,
                        unsigned chunk, bool remove, struct measurement *m) {
    if (!chunk) sci2_scratch_seed(&r->file, (uint8_t *)payload);
    unsigned blocks = chunk ? SCI2_TX_BLOCKS : 3;
    pattern(number, blocks, true);
    struct kui_media_ops media;
    const char *err = r->ops->open(mode, &media);
    if (err) return stop(r, err);
    if (!safe_range(r) || media.blocks(media.ctx) != r->capacity)
        err = stop(r, "Scratch range changed");
    if (!err) err = sci2_scratch_guards(&media, &r->file);
    if (!err) err = transfer(r, &media, chunk, m);
    if (!err) err = sci2_scratch_guards(&media, &r->file);
    err = finish(r, &m->tx, err);
    if (err) return stop(r, err);
    if (!pattern(number, blocks, false)) return stop(r, "Source buffer changed");
    r->ops->line(3, "Pass %u   %s   Remount and verify", number, names[mode]);
    err = file_access(r, false, remove);
    if (err) return err;
    if (m->tx.blocks != blocks) return "DMA block count mismatch";
    if (m->tx.poll_calls != (tx_poll(mode) ? blocks : 0) ||
        m->tx.reply_calls != (tx_reply(mode) ? blocks : 0))
        return "TX callback count mismatch";
    /* Two ready checks around CMD25 and one after its stop token,
     * in addition to one for each accepted data block. */
    if (tx_profile(mode) && (m->tx.ready_calls != blocks + 3 * m->calls ||
        !m->tx.max_ready_us || m->tx.max_ready_us > m->tx.ready_us ||
        m->tx.ready_us > m->elapsed))
        return "Check ready timing";
    return NULL;
}

struct score {
    uint32_t forward, reverse, rematch;
};

static uint64_t total(const struct score *s) {
    return (uint64_t)s->forward + s->reverse;
}

/* Equal lengths. Compare times before integer display rounding, and
 * retain the first challenger on an exact tie. Always rerun the control. */
static enum tx_mode challenger(const struct score *scores) {
    enum tx_mode best = TX_POLL;
    for (enum tx_mode mode = TX_REPLY; mode <= TX_BOTH; ++mode)
        if (total(&scores[mode]) < total(&scores[best])) best = mode;
    return best;
}

static const char *above_target(const struct score *s) {
    uint32_t slow = s->forward > s->reverse ? s->forward : s->reverse;
    if (s->rematch > slow) slow = s->rematch;
    return (uint64_t)slow * TARGET < (uint64_t)SCI2_TX_BLOCKS * 500000u ? "yes" : "no";
}

static void summary(const struct tx_bench *ops, const struct score *scores,
                    enum tx_mode best) {
    ops->line(4, "Mode     Forward    Reverse    Pooled KiB/s");
    for (enum tx_mode mode = TX_HOLD; mode <= TX_BOTH; ++mode) {
        const struct score *s = &scores[mode];
        uint32_t rate = kib_s(2 * SCI2_TX_BLOCKS, total(s));
        ops->line(4 + mode, "%-6s    %4u       %4u       %4u", names[mode],
                  kib_s(SCI2_TX_BLOCKS, s->forward), kib_s(SCI2_TX_BLOCKS, s->reverse), rate);
        ops->record("Pooled %u blocks %s %u KiB/s\r\n", RIP, names[mode], rate);
    }
    const struct score *hold = &scores[TX_HOLD], *pick = &scores[best];
    bool faster = pick->forward < hold->forward && pick->reverse < hold->reverse &&
                  pick->rematch < hold->rematch;
    ops->line(9, "Rematch   Hold %u   %s %u KiB/s", kib_s(SCI2_TX_BLOCKS, hold->rematch),
              names[best], kib_s(SCI2_TX_BLOCKS, pick->rematch));
    ops->line(10, "Above %u all three   Hold %s   %s %s", TARGET, above_target(hold),
              names[best], above_target(pick));
    ops->line(11, "%s faster than Hold all three   %s", names[best], faster ? "yes" : "no");
    ops->record("Rematch Hold %u us %s %u us\r\n"
                "Above %u all three: Hold %s %s %s\r\n"
                "Faster than Hold all three: %s %s\r\n",
                hold->rematch, names[best], pick->rematch, TARGET, above_target(hold),
                names[best], above_target(pick), names[best], faster ? "yes" : "no");
}

const char *sci2_write_bench(const struct tx_bench *ops, uint32_t sample_lba,
                             uint64_t capacity, bool *quarantined) {
    if (!ops || !ops->open || !ops->close || !ops->now_us || !ops->record || !ops->line ||
        !quarantined || *quarantined || capacity > UINT32_MAX || !sample_lba ||
        (uint64_t)sample_lba + SAMPLE_SECTORS >= capacity)
        return "Invalid test card or port";

    struct run state = {.ops = ops, .capacity = capacity, .sample = sample_lba,
                        .quarantined = quarantined};
    ops->line(2, "Creating and verifying a new scratch file");
    const char *err = file_access(&state, true, false);
    if (err) return err;
    ops->record("Scratch %s payload LBA %u blocks %u. 512-byte blocks.\r\n"
                "Hold = 515-byte DMA, early cache writeback, retained DMA setup. No hints.\r\n"
                "Poll = tight data-ready loop. Reply = clock first response at DMA finish.\r\n"
                "Both = Poll + Reply. Each change builds on Hold. Target strictly over 1400 KiB/s.\r\n"
                "1-8: two scored rounds. 9-10: Hold vs fastest pooled challenger. 11-12: probes only.\r\n"
                "Rates include status and sync. Allocation and independent readback excluded.\r\n"
                "Busy counts non-idle bytes. Only P- rows time ready waits including poll overhead.\r\n",
                state.file.path, state.file.first, SCI2_TX_BLOCKS);
    ops->line(2, "Checking SCI2 single and multi-block writes");
    struct measurement smoke = {0};
    err = pass(&state, 0, TX_BOTH, 0, false, &smoke);
    if (err) return err;
    ops->record("CMD24 + two-block CMD25 verified after remount.\r\n"
                "Pass Mode Request Calls Blocks Time_us Sync_us KiB/s Min_us P95_us Max_us "
                "Over100ms TX_blocks Busy_bytes Reply_calls Poll_calls Ready_us Max_ready_us Ready_calls\r\n");
    ops->line(2, "Write and verify    KiB/s including sync");
    struct score scores[TX_BOTH + 1] = {0};
    enum tx_mode best = TX_REFERENCE;
    for (unsigned i = 0; i < PASSES; ++i) {
        if (i == SCORED) best = challenger(scores);
        enum tx_mode mode;
        if (i < SCORED) mode = order[i];
        else if (i == SCORED) mode = TX_HOLD;
        else if (i == SCORED + 1) mode = best;
        else if (i == SCORED + 2) mode = TX_PROFILE_HOLD;
        else mode = TX_PROFILE_HOLD + best - TX_HOLD;
        unsigned number = i + 1;
        struct measurement m = {0};
        ops->line(3, "Pass %u/%u   %s   %u blocks per request", number, PASSES, names[mode], RIP);
        err = pass(&state, number, mode, RIP, number == PASSES, &m);
        if (err) {
            ops->record("Stopped pass %u %s after %u calls, %u TX blocks.\r\n",
                        number, names[mode], m.calls, m.tx.blocks);
            return err;
        }
        ops->record("%u %s %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u\r\n",
                    number, names[mode], RIP, m.calls, SCI2_TX_BLOCKS, m.elapsed, m.sync,
                    kib_s(SCI2_TX_BLOCKS, m.elapsed), m.latency.min, m.latency.p95,
                    m.latency.max, m.latency.over, m.tx.blocks, m.tx.busy_bytes, m.tx.reply_calls,
                    m.tx.poll_calls, m.tx.ready_us, m.tx.max_ready_us, m.tx.ready_calls);
        if (tx_profile(mode)) continue;
        struct score *s = &scores[mode];
        if (i < SCORED / 2) s->forward = m.elapsed;
        else if (i < SCORED) s->reverse = m.elapsed;
        else s->rematch = m.elapsed;
    }
    summary(ops, scores, best);
    ops->line(3, "12 passes verified. Scratch file removed.");
    ops->record("12 passes verified after remount. Scratch file removed. No disc reads.\r\n");
    return NULL;
}
