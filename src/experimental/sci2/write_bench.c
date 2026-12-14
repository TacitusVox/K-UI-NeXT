/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by Michael Goers (TacitusVox)
 * Timed writes target only the interior of a new, verified file. No
 * experimental command can allocate, delete or update filesystem metadata.
 */
#include "write_bench.h"
#include "scratch.h"
#include "plan.h"

/* Keep the same 2 MiB window and reverse the order on round two. */
enum { RIP = 147, WIDE = 256, HALF = WIDE / 2, CALLS = (SCI2_TX_BLOCKS + RIP - 1) / RIP };
_Static_assert(RIP * 512 == 32 * 2352, "Ripper request size");
_Static_assert(SCI2_TX_BLOCKS == 16 * WIDE, "Sixteen 128 KiB requests");
static const char *const names[TX_MODES] = {
    "K-UI", "Poll", "Stage", "Split", "Shift", "Wide", "WideS",
    "P-Poll", "P-Stage", "P-Split", "P-Shift", "P-Wide", "P-WideS"
};
static const enum tx_mode order[] = {
    TX_POLL, TX_STAGE, TX_SPLIT, TX_SHIFT, TX_WIDE, TX_WIDE_S,
    TX_WIDE_S, TX_WIDE, TX_SHIFT, TX_SPLIT, TX_STAGE, TX_POLL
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
    uint32_t samples[CALLS];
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

static unsigned max_request(enum tx_mode mode) {
    return tx_strategy(mode) <= TX_STAGE ? RIP : WIDE;
}

/* Construct all requests before starting the timer. Split and Shift
 * move just one half request from the beginning to the end, shifting
 * every full request by 64 KiB without changing the request counts. */
static unsigned plan(enum tx_mode mode, bool smoke, uint16_t *sizes) {
    if (smoke) {
        sizes[0] = 1;
        sizes[1] = 2;
        return 2;
    }
    enum tx_mode strategy = tx_strategy(mode);
    unsigned count = 0, left = SCI2_TX_BLOCKS;
    while (left) {
        unsigned n = max_request(strategy);
        if ((strategy == TX_SPLIT && count < 2) ||
            (strategy == TX_SHIFT && count == 0)) n = HALF;
        if (n > left) n = left;
        if (count == CALLS || !n) return 0;
        sizes[count++] = n;
        left -= n;
    }
    return count;
}

static const char *transfer(struct run *r, const struct kui_media_ops *media,
                            enum tx_mode mode, bool smoke, struct measurement *m) {
    uint16_t sizes[CALLS];
    unsigned calls = plan(mode, smoke, sizes);
    if (!calls) return stop(r, "Invalid write schedule");
    uint64_t begin = r->ops->now_us(), last = begin;
    uint32_t offset = 0;
    while (m->calls < calls) {
        uint32_t n = sizes[m->calls];
        if (n > SCI2_TX_BLOCKS - offset) return stop(r, "Write outside scratch");
        if (media->write(media->ctx, r->file.first + offset, n,
                         (const uint8_t *)payload + offset * 512u))
            return stop(r, "Write failed");
        uint64_t now = r->ops->now_us();
        if (now < last || now - last < n * 8192u / 25u || now - begin > UINT32_MAX)
            return stop(r, "Check TMU2 timing");
        m->samples[m->calls++] = (uint32_t)(now - last);
        last = now;
        offset += n;
    }
    if (media->sync(media->ctx)) return stop(r, "Write sync failed");
    uint64_t end = r->ops->now_us();
    if (end < last || end - begin > UINT32_MAX) return stop(r, "Check sync timing");
    m->elapsed = (uint32_t)(end - begin);
    m->sync = (uint32_t)(end - last);
    return NULL;
}

static const char *pass(struct run *r, unsigned number, enum tx_mode mode,
                        struct measurement *m) {
    bool smoke = number == 0;
    if (smoke) sci2_scratch_seed(&r->file, (uint8_t *)payload);
    unsigned blocks = smoke ? 3 : SCI2_TX_BLOCKS;
    pattern(number, blocks, true);
    struct kui_media_ops media;
    const char *err = r->ops->open(mode, &media);
    if (err) return stop(r, err);
    if (!safe_range(r) || media.blocks(media.ctx) != r->capacity)
        err = stop(r, "Scratch range changed");
    if (!err) err = sci2_scratch_guards(&media, &r->file);
    if (!err) err = transfer(r, &media, mode, smoke, m);
    if (!err) err = sci2_scratch_guards(&media, &r->file);
    err = finish(r, &m->tx, err);
    if (err) return stop(r, err);
    if (!pattern(number, blocks, false)) return stop(r, "Source buffer changed");
    r->ops->line(3, "Pass %u   %s   Remount and verify", number, names[mode]);
    err = file_access(r, false, number == PASSES);
    if (err) return err;
    if (m->tx.blocks != blocks) return "DMA block count mismatch";
    /* A final block has no successor to stage. Immediately ready blocks
     * also use the regular rearm, so zero staged frames is legitimate. */
    if (m->tx.poll_calls != blocks ||
        m->tx.staged_frames > (tx_stage(mode) ? blocks - m->calls : 0))
        return "TX callback count mismatch";
    /* Two ready checks around CMD25 and one after its stop token,
     * in addition to one for each accepted data block. */
    if (tx_profile(mode) && (m->tx.ready_calls != blocks + 3 * m->calls ||
        !m->tx.max_ready_us || m->tx.max_ready_us > m->tx.ready_us ||
        m->tx.ready_us > m->elapsed || m->tx.slow_calls > m->tx.ready_calls ||
        m->tx.slow_us > m->tx.ready_us))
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
    enum tx_mode best = TX_STAGE;
    for (enum tx_mode mode = TX_SPLIT; mode <= TX_WIDE_S; ++mode)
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
    for (enum tx_mode mode = TX_POLL; mode <= TX_WIDE_S; ++mode) {
        const struct score *s = &scores[mode];
        uint32_t rate = kib_s(2 * SCI2_TX_BLOCKS, total(s));
        ops->line(4 + mode, "%-6s    %4u       %4u       %4u", names[mode],
                  kib_s(SCI2_TX_BLOCKS, s->forward), kib_s(SCI2_TX_BLOCKS, s->reverse), rate);
        ops->record("Pooled %u blocks %s %u KiB/s\r\n", max_request(mode), names[mode], rate);
    }
    const struct score *poll = &scores[TX_POLL], *pick = &scores[best];
    bool faster = pick->forward < poll->forward && pick->reverse < poll->reverse &&
                  pick->rematch < poll->rematch;
    unsigned row = 5 + TX_WIDE_S;
    ops->line(row, "Rematch   Poll %u   %s %u KiB/s", kib_s(SCI2_TX_BLOCKS, poll->rematch),
              names[best], kib_s(SCI2_TX_BLOCKS, pick->rematch));
    ops->line(row + 1, "Above %u all three   Poll %s   %s %s", TARGET, above_target(poll),
              names[best], above_target(pick));
    ops->line(row + 2, "%s faster than Poll all three   %s", names[best], faster ? "yes" : "no");
    ops->record("Rematch Poll %u us %s %u us\r\n"
                "Above %u all three: Poll %s %s %s\r\n"
                "Faster than Poll all three: %s %s\r\n",
                poll->rematch, names[best], pick->rematch, TARGET, above_target(poll),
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
                "Poll/Stage = 147 blocks, last 127. Wide/WideS = 16 x 256 blocks.\r\n"
                "Stage and WideS preload disabled DMA during busy. No hints or early reply.\r\n"
                "Split = 128,128,15 x 256. Shift = 128,15 x 256,128. Same LBAs, same sizes.\r\n"
                "Full request start LBA mod 256: Split/Wide %u Shift %u.\r\n"
                "1-12: two rounds. 13-14: Poll vs fastest challenger. 15-16: wait timing only.\r\n"
                "Rates include status and sync. Allocation and independent readback excluded.\r\n"
                "Busy = non-idle bytes. Staged = disabled preloads. Requests_us in issue order.\r\n",
                state.file.path, state.file.first, SCI2_TX_BLOCKS,
                state.file.first % WIDE, (state.file.first + HALF) % WIDE);
    ops->line(2, "Checking SCI2 single and multi-block writes");
    struct measurement smoke = {0};
    err = pass(&state, 0, TX_STAGE, &smoke);
    if (err) return err;
    ops->record("CMD24 + two-block CMD25 verified after remount.\r\n"
                "Pass Mode Max_blocks Calls Blocks Time_us Sync_us KiB/s Min_us P95_us Max_us "
                "Over100ms TX_blocks Busy_bytes Staged Poll_calls Ready_us Max_ready_us Ready_calls\r\n");
    ops->line(2, "Write and verify    KiB/s including sync");
    struct score scores[TX_WIDE_S + 1] = {0};
    enum tx_mode best = TX_REFERENCE;
    for (unsigned i = 0; i < PASSES; ++i) {
        if (i == SCORED) best = challenger(scores);
        enum tx_mode mode;
        if (i < SCORED) mode = order[i];
        else if (i == SCORED) mode = TX_POLL;
        else if (i == SCORED + 1) mode = best;
        else if (i == SCORED + 2) mode = TX_PROFILE_POLL;
        else mode = TX_PROFILE_POLL + best - TX_POLL;
        unsigned number = i + 1;
        struct measurement m = {0};
        ops->line(3, "Pass %u/%u   %s   up to %u blocks", number, PASSES, names[mode],
                  max_request(mode));
        err = pass(&state, number, mode, &m);
        if (err) {
            ops->record("Stopped pass %u %s after %u calls, %u TX blocks.\r\n",
                        number, names[mode], m.calls, m.tx.blocks);
            return err;
        }
        /* Capture the original order before summarize sorts the samples. */
        ops->record("Requests_us %u", number);
        for (unsigned j = 0; j < m.calls; ++j) ops->record(" %u", m.samples[j]);
        ops->record("\r\n");
        struct latency latency = summarize(m.samples, m.calls, 100000u);
        ops->record("%u %s %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u\r\n",
                    number, names[mode], max_request(mode), m.calls, SCI2_TX_BLOCKS, m.elapsed,
                    m.sync, kib_s(SCI2_TX_BLOCKS, m.elapsed), latency.min, latency.p95,
                    latency.max, latency.over, m.tx.blocks, m.tx.busy_bytes, m.tx.staged_frames,
                    m.tx.poll_calls, m.tx.ready_us, m.tx.max_ready_us, m.tx.ready_calls);
        if (tx_profile(mode)) {
            ops->record("Waits >=1ms %s count %u total_us %u\r\n",
                        names[mode], m.tx.slow_calls, m.tx.slow_us);
            continue;
        }
        struct score *s = &scores[mode];
        if (i < SCORED / 2) s->forward = m.elapsed;
        else if (i < SCORED) s->reverse = m.elapsed;
        else s->rematch = m.elapsed;
    }
    summary(ops, scores, best);
    ops->line(3, "16 passes verified. Scratch file removed.");
    ops->record("16 passes verified after remount. Scratch file removed. No disc reads.\r\n");
    return NULL;
}
