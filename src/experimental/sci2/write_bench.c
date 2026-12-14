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
    "K-UI", "Pipe", "Frame", "Hold", "Hint", "Both", "P-Pipe", "P-Both"
};
static const enum tx_mode order[] = {
    TX_PIPELINE, TX_FRAME, TX_REUSE, TX_HINT, TX_BOTH,
    TX_BOTH, TX_HINT, TX_REUSE, TX_FRAME, TX_PIPELINE,
    TX_PROFILE_PIPE, TX_PROFILE_BOTH
};
enum { PASSES = sizeof order / sizeof order[0] };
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
    /* Two ready checks around CMD25 and one after its stop token,
     * in addition to one for each accepted data block. */
    if (tx_profile(mode) && (m->tx.ready_calls != blocks + 3 * m->calls ||
        !m->tx.max_ready_us || m->tx.max_ready_us > m->tx.ready_us ||
        m->tx.ready_us > m->elapsed))
        return "Check ready timing";
    return NULL;
}

struct pair {
    uint32_t first, second;
    bool skipped;
};

static void summary(const struct tx_bench *ops, const struct pair *results) {
    ops->line(4, "Mode     Forward    Reverse    Pooled KiB/s");
    for (unsigned mode = TX_PIPELINE; mode <= TX_BOTH; ++mode) {
        const struct pair *p = &results[mode];
        if (p->skipped) {
            ops->line(4 + mode, "%-6s   Skipped (hint not accepted)", names[mode]);
            ops->record("Pooled %u blocks %s skipped (incomplete hints)\r\n", RIP, names[mode]);
            continue;
        }
        uint32_t rate = kib_s(2 * SCI2_TX_BLOCKS, (uint64_t)p->first + p->second);
        ops->line(4 + mode, "%-6s    %4u       %4u       %4u", names[mode],
                  kib_s(SCI2_TX_BLOCKS, p->first), kib_s(SCI2_TX_BLOCKS, p->second), rate);
        ops->record("Pooled %u blocks %s %u KiB/s\r\n", RIP, names[mode], rate);
    }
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
                "Pipe = pipelined SCI2. Frame = token + data + CRC in one DMA with early cache flush.\r\n"
                "Hold = Frame with DMA setup retained within CMD25. Hint = Pipe + ACMD23.\r\n"
                "Both = Hold + ACMD23. Hints count accepted commands. Unsupported means fallback.\r\n"
                "Rates include status and sync. Allocation and independent readback excluded.\r\n"
                "Busy counts non-idle bytes. Only P- rows time ready waits including poll overhead.\r\n",
                state.file.path, state.file.first, SCI2_TX_BLOCKS);
    ops->line(2, "Checking SCI2 single and multi-block writes");
    struct measurement smoke = {0};
    err = pass(&state, 0, TX_REUSE, 0, false, &smoke);
    if (err) return err;
    ops->record("CMD24 + two-block CMD25 verified after remount.\r\n"
                "Pass Mode Request Calls Blocks Time_us Sync_us KiB/s Min_us P95_us Max_us "
                "Over100ms TX_blocks Busy_bytes Hints Unsupported Ready_us Max_ready_us Ready_calls\r\n");
    ops->line(2, "Write and verify    KiB/s including sync");
    struct pair results[TX_MODES] = {0};
    for (unsigned i = 0; i < PASSES; ++i) {
        enum tx_mode mode = order[i];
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
                    m.latency.max, m.latency.over, m.tx.blocks, m.tx.busy_bytes, m.tx.hints,
                    m.tx.unsupported, m.tx.ready_us, m.tx.max_ready_us, m.tx.ready_calls);
        if (tx_profile(mode)) continue;
        struct pair *p = &results[mode];
        if (tx_hint(mode) && (m.tx.unsupported || m.tx.hints != m.calls)) p->skipped = true;
        if (p->first) p->second = m.elapsed;
        else p->first = m.elapsed;
    }
    summary(ops, results);
    ops->line(3, "12 passes verified. Scratch file removed.");
    ops->record("12 passes verified after remount. Scratch file removed. No disc reads.\r\n");
    return NULL;
}
