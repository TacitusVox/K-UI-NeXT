/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by TacitusVox
 * Read whole SD frames from continuous SCI captures.
 */
#include "reader.h"

struct burst {
    uint32_t lba, blocks, bytes;
    uint8_t *wire, *dst;
};

static bool overlaps(const void *a, size_t na, const void *b, size_t nb) {
    uintptr_t x = (uintptr_t)a, y = (uintptr_t)b;
    return x <= y ? y - x < na : x - y < nb;
}

bool sci2_prepare(struct sci2_reader *reader, uint8_t *slots, size_t bytes, uint32_t blocks) {
    if (!reader) return false;
    reader->slots = NULL;
    if (!slots || ((uintptr_t)slots & 31u) || blocks < 2 || blocks > 128 ||
        bytes < SCI2_SLOT_BYTES(blocks) ||
        (uintptr_t)slots > UINTPTR_MAX - SCI2_SLOT_BYTES(blocks) ||
        overlaps(reader, sizeof *reader, slots, SCI2_SLOT_BYTES(blocks)))
        return false;

    for (unsigned i = 0; i < 256; ++i) {
        unsigned reverse = 0;
        uint16_t crc = (uint16_t)(i << 8);
        for (unsigned bit = 0; bit < 8; ++bit) {
            reverse = (reverse << 1) | ((i >> bit) & 1u);
            crc = (uint16_t)((crc << 1) ^ ((crc & 0x8000u) ? 0x1021u : 0));
        }
        reader->reverse[i] = (uint8_t)reverse;
        reader->crc[i] = crc;
    }
    reader->burst_blocks = blocks;
    reader->slots = slots;
    reader->dma_retries = reader->bursts = reader->pio_blocks = reader->tail_blocks = reader->max_gap = 0;
    return true;
}

/* Separate the inner loop so both tables stay in registers on SH-4. */
static bool decode(const uint8_t *raw, uint8_t *dst, const uint8_t *reverse,
                   const uint16_t *table) {
    uint16_t crc = 0;
    for (unsigned i = 0; i < 512; ++i) {
        uint8_t value = reverse[raw[i]];
        dst[i] = value;
        crc = (uint16_t)((crc << 8) ^ table[(crc >> 8) ^ value]);
    }
    return reverse[raw[512]] == (crc >> 8) && reverse[raw[513]] == (uint8_t)crc;
}

/* Only inspect a slot after its DMA has finished. The command path
 * consumed the first token. Further frames start at an
 * arbitrary offset. A non-fill byte other than a token is never skipped. */
static enum sci2_result unpack(struct sci2_reader *r, const struct burst *b, uint32_t *missing) {
    const uint8_t *p = b->wire, *end = p + b->bytes;
    uint8_t *dst = b->dst;
    uint32_t block = 0;
    for (; block < b->blocks; ++block) {
        if (block) {
            const uint8_t *start = p;
            while (p < end && *p == 0xff) ++p;
            uint32_t gap = (uint32_t)(p - start);
            if (gap > r->max_gap) r->max_gap = gap;
            if (p == end) break;
            if (r->reverse[*p++] != 0xfe) return SCI2_TOKEN;
        }
        if (end - p < 514) break;
        if (!decode(p, dst, r->reverse, r->crc)) return SCI2_CRC;
        p += 514;
        dst += 512;
    }
    *missing = b->blocks - block;
    return *missing ? SCI2_SHORT : SCI2_OK;
}

/* CMD18 already consumed the first token. Subsequent frames can have
 * seven fill bytes, one token, 512 data bytes and two CRC bytes. With
 * zero actual fill, 64 frames plus alignment and the two post-DMA bytes
 * still end inside the one reserved sector. Keep the original slot stride. */
static uint32_t wide_bytes(uint32_t n) {
    return (514u + (n - 1u) * 522u + 31u) & ~31u;
}

uint32_t sci2_burst_limit(const struct sci2_reader *r, const struct sci2_card *c) {
    if (!c->wide_gap) return r->burst_blocks;
    uint32_t n = r->burst_blocks < 64 ? r->burst_blocks : 64;
    /* At most 4 extra bytes per frame, so dropping one always suffices. */
    if (wide_bytes(n) > SCI2_CAPTURE_BYTES(r->burst_blocks)) --n;
    return n;
}

static enum sci2_result quarantine(struct sci2_card *card) {
    card->poisoned = true;
    card->ready = false;
    return SCI2_POISONED;
}

static enum sci2_result start_burst(struct sci2_reader *r, struct sci2_card *c,
                                     const struct burst *b) {
    enum sci2_result status = sci2_begin(c, b->lba, b->blocks);
    if (status != SCI2_OK) return status;
    if (!c->io.start(c->io.ctx, b->wire, b->bytes)) return quarantine(c);
    ++r->bursts;
    return SCI2_OK;
}

static enum sci2_result finish_burst(struct sci2_card *c) {
    enum sci2_result status = c->io.finish(c->io.ctx);
    if (status != SCI2_OK && status != SCI2_SHORT) return quarantine(c);
    enum sci2_result stopped = sci2_stop(c);
    return stopped == SCI2_OK ? status : stopped;
}

/* Recovery is limited to an insufficient framing budget in a completed
 * capture. Never mask a bad CRC, a data error token or a DMA fault. */
static enum sci2_result read_exact(struct sci2_reader *r, struct sci2_card *c,
                                   const struct burst *b) {
    r->pio_blocks += b->blocks;
    return sci2_read_pio(c, b->lba, b->blocks, b->dst);
}

/* Only parser shortages reach recovery. The card is idle and both slots
 * have been released by DMA. A gap of 4..7 can truncate the final frame.
 * Reuse that slot for a single checked two-block retry ending at the same
 * LBA. Re-reading the penultimate sector keeps this a CMD18 transfer. */
static enum sci2_result finish_decode(struct sci2_reader *r, struct sci2_card *c,
                                       const struct burst *b, enum sci2_result status,
                                       uint32_t missing) {
    if (status != SCI2_OK && status != SCI2_SHORT) return status;
    if (r->max_gap > 3 && r->max_gap <= 7) c->wide_gap = true;
    if (status == SCI2_OK) return SCI2_OK;
    if (missing == 1 && c->wide_gap && r->max_gap <= 7) {
        uint32_t skip = b->blocks - 2;
        struct burst retry = {b->lba + skip, 2, SCI2_CAPTURE_BYTES(2), b->wire,
                              b->dst + skip * 512u};
        status = start_burst(r, c, &retry);
        if (status != SCI2_OK) return status;
        ++r->dma_retries;
        status = finish_burst(c);
        if (status != SCI2_OK) return status;
        status = unpack(r, &retry, &missing);
        if (status != SCI2_SHORT) return status;
    }
    return read_exact(r, c, b);
}

static enum sci2_result validate(struct sci2_reader *r, struct sci2_card *c,
                                 uint32_t lba, uint32_t count, void *out) {
    if (!r || !c || !out || !count || !r->slots || !c->io.start || !c->io.finish)
        return SCI2_ARGUMENT;
    if (c->poisoned) return SCI2_POISONED;
    if (c->active) return SCI2_BUSY;
    if (!c->ready) return SCI2_CARD;
    uint64_t end = (uint64_t)lba + count;
    uint64_t limit = c->block_addressed ? (UINT64_C(1) << 32) : (UINT64_C(1) << 23);
    if (end > c->blocks || end > limit || count > UINT32_MAX / 512u ||
        (uintptr_t)out > UINTPTR_MAX - count * 512u)
        return SCI2_RANGE;
    uint32_t stride = SCI2_CAPTURE_BYTES(r->burst_blocks);
    if (overlaps(out, count * 512u, r->slots, 2u * stride) ||
        overlaps(out, count * 512u, r, sizeof *r))
        return SCI2_ARGUMENT;

    r->dma_retries = r->bursts = r->pio_blocks = r->tail_blocks = r->max_gap = 0;
    return SCI2_OK;
}

/* Internal calls share the range check and per-request counters. */
static enum sci2_result read_bursts(struct sci2_reader *r, struct sci2_card *c,
                                    uint32_t lba, uint32_t count, uint8_t *dst) {
    uint32_t stride = SCI2_CAPTURE_BYTES(r->burst_blocks);
    uint64_t end = (uint64_t)lba + count;
    uint64_t limit = c->block_addressed ? (UINT64_C(1) << 32) : (UINT64_C(1) << 23);
    /* Even with zero fill the capture overshoots by less than one block.
     * Reserve one following sector on the card. Never ask DMA to clock
     * beyond the last LBA or a single-block request. */
    uint32_t remaining = count - (end == c->blocks || end == limit);
    struct burst prev = {0};
    unsigned slot = 0;
    while (remaining >= 2) {
        uint32_t cap = sci2_burst_limit(r, c);
        uint32_t n = remaining < cap ? remaining : cap;
        if (c->wide_gap && n > 2 && remaining == n + 1) --n;
        uint32_t bytes = SCI2_CAPTURE_BYTES(n);
        if (c->wide_gap && wide_bytes(n) > bytes) bytes = wide_bytes(n);
        struct burst next = {lba, n, bytes, r->slots + slot * stride, dst};
        enum sci2_result status = start_burst(r, c, &next);
        if (status != SCI2_OK) return status;

        uint32_t missing = 0;
        enum sci2_result checked = prev.blocks ? unpack(r, &prev, &missing) : SCI2_OK;
        /* Join even after a bad CRC. A short DMA is a transport error,
         * never a reason to retry the previous frame. */
        status = finish_burst(c);
        if (status != SCI2_OK) return status;
        if (prev.blocks) {
            checked = finish_decode(r, c, &prev, checked, missing);
            if (checked != SCI2_OK) return checked;
        }

        prev = next;
        slot ^= 1;
        remaining -= n;
        count -= n;
        dst += n * 512u;
        if (count) lba += n;
    }

    if (prev.blocks) {
        uint32_t missing = 0;
        enum sci2_result status = unpack(r, &prev, &missing);
        status = finish_decode(r, c, &prev, status, missing);
        if (status != SCI2_OK) return status;
    }
    if (!count) return SCI2_OK;
    r->tail_blocks = count;
    struct burst tail = {.lba = lba, .blocks = count, .dst = dst};
    return read_exact(r, c, &tail);
}

enum sci2_result sci2_read(struct sci2_reader *r, struct sci2_card *c,
                           uint32_t lba, uint32_t count, void *out) {
    enum sci2_result status = validate(r, c, lba, count, out);
    return status == SCI2_OK ? read_bursts(r, c, lba, count, out) : status;
}

/* The first token was already consumed. Exact DMA captures all remaining
 * bytes including the low CRC in RDR. The hardware overrun consumes one
 * further byte, which must be idle fill for continuation to work. */
static uint32_t exact_bytes(uint32_t blocks, unsigned gap) {
    return 514u + (blocks - 1) * (515u + gap);
}

static bool uniform(const uint8_t *wire, uint32_t blocks, unsigned gap) {
    for (unsigned i = 1; i < blocks; ++i) {
        const uint8_t *p = wire + exact_bytes(i, gap);
        for (unsigned j = 0; j < gap; ++j)
            if (p[j] != 0xff) return false;
        if (p[gap] != 0x7f) return false; /* raw, bit-reversed 0xfe */
    }
    return true;
}

/* SCI2_SHORT here means the observed fill count changed. A card error
 * token or bus fault is fatal. Never skip a non-fill byte to find a token. */
static enum sci2_result next_token(struct sci2_card *c) {
    for (unsigned i = 1; i <= c->stream_gap; ++i) {
        uint8_t v;
        if (!c->io.exchange(c->io.ctx, 0xff, &v)) return quarantine(c);
        if (v != 0xfe && v != 0xff) return SCI2_TOKEN;
        if ((v == 0xfe) != (i == c->stream_gap)) return SCI2_SHORT;
    }
    return SCI2_OK;
}

static enum sci2_result stop_stream(struct sci2_card *c, enum sci2_result result) {
    if (c->poisoned) return SCI2_POISONED;
    enum sci2_result stopped = sci2_stop(c);
    return stopped == SCI2_OK ? result : stopped;
}

static enum sci2_result stream(struct sci2_reader *r, struct sci2_card *c,
                               uint32_t lba, uint32_t count, uint8_t *dst,
                               uint32_t *streamed) {
    enum sci2_result rc;
    uint32_t requested = count;
    uint32_t stride = SCI2_CAPTURE_BYTES(r->burst_blocks);
    if (!c->stream_gap) {
        /* Train from a real, fully verified prefix of the request.
         * Eight blocks fit even with seven idle bytes between frames. */
        uint32_t n = r->burst_blocks < 8 ? r->burst_blocks : 8;
        rc = read_bursts(r, c, lba, n, dst);
        if (rc != SCI2_OK) return rc;
        lba += n;
        count -= n;
        dst += n * 512u;
        if (!r->max_gap || r->max_gap > 7 || r->dma_retries || r->pio_blocks ||
            !uniform(r->slots, n, r->max_gap)) {
            c->stream_gap = UINT8_MAX;
            return read_bursts(r, c, lba, count, dst);
        }
        c->stream_gap = (uint8_t)r->max_gap;
        if (count < 2) return read_bursts(r, c, lba, count, dst);
    }

    /* Bound the overshoot to one reserved sector if gaps shrink to zero.
     * The two slots retain their original stride even when we shorten an arm. */
    uint32_t cap = sci2_burst_limit(r, c);
    if (cap > 64) cap = 64;
    if (exact_bytes(cap, c->stream_gap) > stride) --cap;
    rc = sci2_begin(c, lba, count);
    if (rc != SCI2_OK) return rc;
    *streamed = count;
    struct burst prev = {0};
    unsigned slot = 0;
    for (;;) {
        uint32_t n = count < cap ? count : cap;
        if (n > 2 && count == n + 1) --n;
        struct burst b = {lba, n, exact_bytes(n, c->stream_gap), r->slots + slot * stride, dst};
        if (!c->io.start_stream(c->io.ctx, b.wire, b.bytes)) return quarantine(c);
        ++r->bursts;
        ++c->stream_arms;
        /* The existing decoder can already use a short final arm. */
        if (n >= 8 && c->on_dma) c->on_dma(c->arg, n);
        uint32_t missing = 0;
        enum sci2_result prior = prev.blocks ? unpack(r, &prev, &missing) : SCI2_OK;
        rc = c->io.finish(c->io.ctx);
        if (rc != SCI2_OK && rc != SCI2_SHORT) return quarantine(c);
        if (rc != SCI2_OK || prior != SCI2_OK)
            return stop_stream(c, rc != SCI2_OK ? rc : prior);

        /* Check boundaries before asking for another token. Decode and CRC
         * the payload during the next DMA, never reading an active slot. */
        if (!uniform(b.wire, n, c->stream_gap)) {
            rc = unpack(r, &b, &missing);
            if (rc != SCI2_OK && rc != SCI2_SHORT) return stop_stream(c, rc);
            break;
        }
        if (count == n) {
            rc = unpack(r, &b, &missing);
            return stop_stream(c, rc);
        }
        rc = next_token(c);
        if (rc == SCI2_SHORT) {
            rc = unpack(r, &b, &missing);
            if (rc != SCI2_OK) return stop_stream(c, rc);
            lba += n;
            count -= n;
            dst += n * 512u;
            break;
        }
        if (rc != SCI2_OK) return stop_stream(c, rc);
        prev = b;
        slot ^= 1;
        count -= n;
        lba += n;
        dst += n * 512u;
    }

    /* Spacing changed. Only reopen at the first unverified sector after
     * a confirmed stop, once, using bounded reads for the whole suffix. */
    rc = sci2_stop(c);
    if (rc != SCI2_OK) return rc;
    if (!c->stream_restarts && c->recovery)
        c->recovery->first_gap_after = c->recovery->read_blocks + requested - count;
    ++c->stream_restarts;
    c->stream_gap = UINT8_MAX;
    *streamed -= count;
    return read_bursts(r, c, lba, count, dst);
}

enum sci2_result sci2_read_stream(struct sci2_reader *r, struct sci2_card *c,
                                  uint32_t lba, uint32_t count, void *out) {
    enum sci2_result rc = validate(r, c, lba, count, out);
    if (rc != SCI2_OK) return rc;
    uint64_t end = (uint64_t)lba + count;
    uint64_t limit = c->block_addressed ? (UINT64_C(1) << 32) : (UINT64_C(1) << 23);
    bool eligible = c->io.start_stream && c->io.exchange &&
                    count > sci2_burst_limit(r, c) && end != c->blocks && end != limit;
    struct sci2_recovery *a = c->recovery;
    uint32_t prefix = r->burst_blocks < 8 ? r->burst_blocks : 8;
    bool probe = a && a->delay && a->clean >= a->delay && c->stream_gap == UINT8_MAX &&
                 eligible && count >= prefix + 2;
    if (probe) {
        /* Train from scratch with the configured prefix (at most eight
         * blocks), leaving room for at least two streamed blocks. */
        c->stream_gap = 0;
        ++a->attempts;
        a->clean = 0;
    }
    uint32_t streamed = 0, before = c->stream_restarts;
    rc = eligible && c->stream_gap <= 7 ? stream(r, c, lba, count, out, &streamed)
                                        : read_bursts(r, c, lba, count, out);
    if (!a || rc != SCI2_OK) return rc;

    /* A first calibration rejection never schedules a probe. Only a
     * confirmed spacing change on a working stream starts this policy.
     * Wait 128 KiB to 4 MiB on unstable media. One MiB of successful
     * streaming resets the delay for an unrelated future incident. */
    if (before != c->stream_restarts || (probe && !streamed)) {
        if (a->delay < 8192) a->delay = a->delay ? a->delay * 2 : 256;
        a->clean = 0;
    } else if (streamed) {
        if (probe) ++a->recoveries;
        if (a->delay && (a->clean += streamed) >= 2048) a->delay = 0;
    } else if (eligible && a->delay && c->stream_gap == UINT8_MAX) {
        if (!r->max_gap || r->max_gap > 7 || r->dma_retries || r->pio_blocks != r->tail_blocks)
            a->clean = 0;
        else if (a->clean < a->delay)
            a->clean += count;
    }
    a->read_blocks += count;
    a->stream_blocks += streamed;
    return SCI2_OK;
}
