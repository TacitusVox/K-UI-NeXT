/* SPDX-License-Identifier: GPL-3.0-only
 * Model a selected SPI card across the byte / continuous receive boundary.
 * Card tests separately check command CRC and identification.
 */
#include "media.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { MAX = 2048 };
static struct sci2_reader reader;
static _Alignas(32) uint8_t arena[32 + SCI2_SLOT_BYTES(128) + 32];
static uint8_t *const slots = arena + 32;
static uint8_t output[MAX * 512 + 2];

enum fault { GOOD, BIT_FLIP, WRONG_CRC, BAD_TOKEN, NO_STOP, NO_ARM, NO_END, SHORT_DMA,
             BAD_RDR, NO_EXCHANGE, WIDER_INSIDE, WIDER_BETWEEN };
struct model {
    uint32_t sector, arg, left, index, gap, fill, size, test_lba;
    unsigned begins, stops, starts, finishes, cmd, response;
    bool selected, streaming, moving, check_overlap;
    unsigned timeout_at; /* One-based read command, zero disables injection. */
    bool omit_r1;
    uint8_t *wire;
    uint16_t crc;
    enum fault fault, retry_fault;
    /* Optional DMA-only schedule checks, including addresses of repairs. */
    const struct sci2_card *card;
    uint32_t next_lba, remaining, slot_end[2];
    unsigned wide_limit, retries;
    /* A stream can change its inter-frame spacing after calibration. */
    const struct sci2_card *stream_card;
    unsigned arms, first_arm;
    bool exact;
    uint8_t *last_arm;
};

static uint8_t value(uint32_t lba, unsigned offset) {
    return (uint8_t)(lba * 19 + offset * 7 + (lba >> 8));
}

static uint8_t next(struct model *m) {
    if (m->fill) {
        --m->fill;
        return 0xff;
    }
    uint32_t i = m->index++;
    if (i == 0) {
        m->crc = 0;
        return (m->fault == BAD_TOKEN && m->sector == m->test_lba) ? 0x0d : 0xfe;
    }
    if (i <= 512) {
        uint8_t b = value(m->sector, i - 1);
        m->crc ^= (uint16_t)b << 8;
        for (unsigned j = 0; j < 8; ++j)
            m->crc = (m->crc << 1) ^ ((m->crc & 32768) ? 0x1021 : 0);
        if (m->fault == BIT_FLIP && m->sector == m->test_lba && i == 123) b ^= 4;
        return b;
    }
    if (i == 513) return m->crc >> 8;
    assert(i == 514);
    uint8_t low = (uint8_t)m->crc;
    if (m->fault == WRONG_CRC && m->sector == m->test_lba) low ^= 1;
    m->index = 0;
    m->fill = m->gap == UINT32_MAX ? m->sector % 7 : m->gap;
    ++m->sector;
    if (m->cmd == 17) m->streaming = false;
    return low;
}

static bool select_card(void *ctx, bool active) {
    struct model *m = ctx;
    assert(!m->moving && m->selected != active);
    m->selected = active;
    return true;
}

static bool byte(void *ctx, uint8_t tx, uint8_t *rx) {
    struct model *m = ctx;
    assert(!m->moving);
    *rx = 0xff;
    if (!m->selected) return tx == 0xff;
    if (m->left) {
        if (--m->left) m->arg = (m->arg << 8) | tx;
        else m->response = m->cmd == 12 ? 2 : 1;
    } else if (tx != 0xff) {
        m->cmd = tx & 63;
        assert(m->cmd == 17 || m->cmd == 18 || m->cmd == 12);
        assert(m->streaming == (m->cmd == 12));
        m->left = 5;
        m->arg = 0;
    } else if (m->response) {
        if (--m->response) *rx = 0x42;
        else if (m->cmd == 12) {
            ++m->stops;
            m->streaming = false;
            *rx = m->fault == NO_STOP ? 4 : 0;
        } else {
            ++m->begins;
            m->sector = m->arg;
            m->streaming = true;
            m->index = 0;
            bool timeout = m->begins == m->timeout_at;
            m->fill = timeout ? UINT32_MAX : 1;
            *rx = timeout && m->omit_r1 ? 0xff : 0;
        }
    } else if (m->streaming) {
        if (m->fault == NO_EXCHANGE && m->arms) return false;
        *rx = next(m);
    }
    return true;
}

static bool start(void *ctx, uint8_t *wire, uint32_t size) {
    struct model *m = ctx;
    assert(m->selected && m->streaming && !m->moving && m->index == 1);
    assert(!((uintptr_t)wire % 32) && !(size % 32));
    uint32_t stride = SCI2_CAPTURE_BYTES(reader.burst_blocks);
    assert(size <= stride && size >= 1028);
    unsigned slot = (m->starts - m->retries) % 2;
    if (m->card && m->sector < m->next_lba) {
        /* Only a two-block repair can reuse an earlier slot. */
        slot = wire == slots ? 0 : 1;
        assert(m->card->wide_gap && size == SCI2_CAPTURE_BYTES(2));
        assert(m->sector + 2 == m->slot_end[slot]);
        m->slot_end[slot] = 0;
        ++m->retries;
        m->fault = m->retry_fault;
        m->test_lba = m->sector + 1;
    } else if (m->card) {
        bool wide = m->card->wide_gap;
        uint32_t n = wide ? m->wide_limit : reader.burst_blocks;
        assert(sci2_burst_limit(&reader, m->card) == n);
        if (n > m->remaining) n = m->remaining;
        if (wide && n > 2 && m->remaining == n + 1) --n;
        assert(n >= 2 && m->sector == m->next_lba);
        if (!wide || n <= 13) assert(size == SCI2_CAPTURE_BYTES(n));
        else assert(size >= 514 + (n - 1) * 522);
        /* Even with no fill, the two overrun bytes must leave the one
         * reserved following sector incomplete. */
        assert(size + 2 < 514 + n * 515);
        m->remaining -= n;
        m->next_lba += n;
        m->slot_end[slot] = m->next_lba;
    }
    if (m->stream_card) assert(wire == slots || wire == slots + stride);
    else assert(wire == slots + slot * stride);
    if (m->fault == NO_ARM) return false;
    ++m->starts;
    m->exact = false;
    m->moving = true;
    m->wire = wire;
    m->size = size;
    return true;
}

static bool start_stream(void *ctx, uint8_t *wire, uint32_t bytes) {
    struct model *m = ctx;
    unsigned gap = m->stream_card->stream_gap;
    assert(gap && gap <= 7 && m->cmd == 18);
    assert(m->selected && m->streaming && !m->moving && m->index == 1 && !m->fill);
    /* Like the real receiver, DMA moves bytes-1 and RDR supplies the last. */
    unsigned stride = SCI2_CAPTURE_BYTES(reader.burst_blocks);
    assert(bytes >= 514 && bytes <= stride && (bytes - 514) % (515 + gap) == 0);
    unsigned n = 1 + (bytes - 514) / (515 + gap);
    assert(n <= reader.burst_blocks && n <= 64 && bytes + 1 < 514 + n * 515);
    assert((wire == slots || wire == slots + stride) && wire != m->last_arm);
    if (m->fault == NO_ARM) return false;
    if (!m->arms) {
        m->first_arm = m->sector;
        if (m->fault == WIDER_INSIDE) ++m->gap;
    }
    ++m->arms;
    ++m->starts;
    m->moving = m->exact = true;
    m->last_arm = m->wire = wire;
    m->size = bytes;
    return true;
}

static enum sci2_result finish(void *ctx) {
    struct model *m = ctx;
    assert(m->moving && m->selected);
    ++m->finishes;
    if (m->fault == NO_END) return SCI2_POISONED;
    m->moving = false;
    if (m->fault == SHORT_DMA) return SCI2_SHORT;
    if (m->check_overlap && m->finishes == 2) {
        uint32_t n = reader.burst_blocks;
        assert(output[1] == value(7, 0) && output[n * 512] == value(6 + n, 511));
    }
    /* No bytes in the current capture exist until finish. */
    for (uint32_t i = 0; i < m->size; ++i) {
        if (m->exact && i + 1 == m->size && m->arms == 1 && m->fault == WIDER_BETWEEN)
            ++m->gap;
        uint8_t b = next(m), raw = 0;
        for (unsigned bit = 0; bit < 8; ++bit) raw |= ((b >> bit) & 1u) << (7 - bit);
        m->wire[i] = raw;
    }
    if (m->exact && m->fault == BAD_RDR && m->sector - 1 == m->test_lba)
        m->wire[m->size - 1] ^= 1;
    if (!m->exact) (void)next(m);
    (void)next(m);
    return SCI2_OK;
}

/* The port's bulk receive returns raw wire bytes, still bit-reversed. */
static bool receive(void *ctx, uint8_t *raw, uint32_t n) {
    for (uint32_t i = 0; i < n; ++i) {
        uint8_t b, r = 0;
        if (!byte(ctx, 0xff, &b)) return false;
        for (unsigned bit = 0; bit < 8; ++bit) r |= ((b >> bit) & 1u) << (7 - bit);
        raw[i] = r;
    }
    return true;
}

static struct sci2_card attach(struct model *m) {
    struct sci2_card c = {.io = {.ctx = m, .select = select_card, .exchange = byte, .receive = receive,
                                .start = start, .finish = finish},
                          .ready = true, .block_addressed = true,
                          .blocks = UINT64_C(1) << 32};
    return c;
}

static void good(uint32_t lba, uint32_t n, unsigned gap, unsigned tail, unsigned recovery) {
    struct model m = {.gap = gap, .check_overlap = lba == 7 && !recovery};
    struct sci2_card c = attach(&m);
    assert(n <= MAX);
    memset(output, 0xaa, sizeof output);
    struct sci2_media dev = {.reader = &reader, .card = &c};
    struct kui_media_ops media = sci2_read_only(&dev);
    assert(!media.write && !media.sync && media.blocks(media.ctx) == c.blocks);
    assert(media.read(media.ctx, lba, n, output + 1) == 0 && dev.result == SCI2_OK);
    assert(!c.poisoned && c.ready && !c.active && !m.moving && !m.selected && !m.streaming);
    assert(m.starts == m.finishes && reader.bursts == m.starts);
    assert(reader.tail_blocks == tail && reader.pio_blocks == tail + recovery);
    assert(output[0] == 0xaa && output[n * 512 + 1] == 0xaa);
    for (uint32_t i = 0; i < n * 512; ++i)
        assert(output[1 + i] == value(lba + i / 512, i % 512));
}

static void dma_read(struct sci2_card *c, unsigned limit, uint32_t lba, unsigned n,
                     unsigned gap, unsigned retries) {
    struct model *m = c->io.ctx;
    *m = (struct model){.card = c, .gap = gap, .next_lba = lba,
                        .remaining = n, .wide_limit = limit};
    memset(output, 0xaa, n * 512 + 2);
    assert(sci2_read(&reader, c, lba, n, output + 1) == SCI2_OK);
    assert(!m->remaining && m->begins == m->starts && m->starts == m->finishes);
    assert(m->stops == m->starts && reader.bursts == m->starts);
    assert(m->retries == retries && reader.dma_retries == retries);
    assert(reader.max_gap == gap && !reader.pio_blocks && !reader.tail_blocks);
    assert(!c->active && !c->poisoned && !m->moving && !m->selected && !m->streaming);
    assert(c->ready);
    assert(output[0] == 0xaa && output[n * 512 + 1] == 0xaa);
    for (uint32_t i = 0; i < n * 512; ++i)
        assert(output[1 + i] == value(lba + i / 512, i % 512));
}

static void card_gaps(unsigned limit) {
    struct model m;
    unsigned cap = reader.burst_blocks;
    for (unsigned n = 64; n <= MAX; n *= 32) {
        struct sci2_card c = attach(&m);
        unsigned repairs = cap <= 13 ? 0 : n <= cap ? 1 : 2;
        dma_read(&c, limit, 4096, n, 7, repairs);
        assert(c.wide_gap);
        dma_read(&c, limit, 4096, n, 7, 0);
        if (limit > 2) dma_read(&c, limit, 4096, limit + 1, 7, 0);
        /* The gap vanishes beside the last LBA of this same card. */
        dma_read(&c, limit, UINT32_MAX - 64, 64, 0, 0);
        assert(m.sector == UINT32_MAX);
        c = attach(&m);
        dma_read(&c, limit, 4096, n, 1, 0);
        assert(!c.wide_gap && m.starts == (n + cap - 1) / cap);
    }
}

static void failed_repair(enum fault fault, enum sci2_result want) {
    struct model m = {.gap = 7, .next_lba = 100, .remaining = 128, .retry_fault = fault};
    struct sci2_card c = attach(&m);
    m.card = &c;
    assert(sci2_read(&reader, &c, 100, 128, output) == want);
    assert(m.begins == 2 && m.stops == 2 && m.retries == 1 && !reader.pio_blocks);
    assert(!c.active && !m.moving && !m.selected && !m.streaming);
}

/* Keep the same card session across requests. Compare its cumulative
 * counters with an independent count of the commands seen on the wire. */
static void stream_read(struct sci2_card *c, unsigned gap, uint32_t lba, unsigned n,
                        enum fault fault) {
    struct model *m = c->io.ctx;
    *m = (struct model){.stream_card = c, .gap = gap, .fault = fault};
    unsigned commands = c->commands, arms = c->stream_arms;
    assert(n <= MAX);
    memset(output, 0xaa, n * 512 + 2);
    assert(sci2_read_stream(&reader, c, lba, n, output + 1) == SCI2_OK);
    assert(c->commands - commands == m->begins && c->stream_arms - arms == m->arms);
    assert(m->starts == m->finishes && m->starts == reader.bursts);
    assert(c->ready && !c->poisoned && !c->active && !m->moving && !m->selected && !m->streaming);
    assert(output[0] == 0xaa && output[n * 512 + 1] == 0xaa);
    for (unsigned i = 0; i < n * 512; ++i)
        assert(output[1 + i] == value(lba + i / 512, i % 512));
}

static void stream_profile(unsigned gap, unsigned limit) {
    struct model m;
    struct sci2_card c = attach(&m);
    c.io.start_stream = start_stream;
    unsigned prefix = reader.burst_blocks < 8 ? reader.burst_blocks : 8;
    unsigned cap = limit < 64 ? limit : 64;
    stream_read(&c, gap, 100, MAX, GOOD);
    assert(c.stream_gap == gap && !c.stream_restarts && !reader.pio_blocks);
    assert(m.begins == 2 && m.stops == 2 && m.starts == m.arms + 1);
    assert(m.first_arm == 100 + prefix && m.arms == (MAX - prefix + cap - 1) / cap);
    const unsigned sizes[] = {2, 24, 4, 48, 8, 64, limit + 1, MAX};
    for (unsigned i = 0; i < sizeof sizes / sizeof *sizes; ++i) {
        unsigned n = sizes[i];
        stream_read(&c, gap, 3000 + 13 * i, n, GOOD);
        assert(m.begins == 1 && m.stops == 1 && !reader.pio_blocks);
        if (n > limit) assert(m.arms == (n + cap - 1) / cap);
        else assert(!m.arms && m.starts == 1);
    }
    /* Preserve the reserved final sector even if the card address wraps. */
    stream_read(&c, gap, UINT32_MAX - 255, 256, GOOD);
    assert(!m.arms && m.sector == 0 && !c.stream_restarts);
    assert(reader.tail_blocks == (limit == 2 ? 2 : 1));
}

static void stream_fallback(void) {
    struct model m;
    struct sci2_card c = attach(&m);
    stream_read(&c, 1, 100, 64, GOOD);
    assert(m.begins > 1 && !m.arms);
    const unsigned gaps[] = {0, UINT32_MAX, 8};
    for (unsigned i = 0; i < sizeof gaps / sizeof *gaps; ++i) {
        c = attach(&m);
        c.io.start_stream = start_stream;
        stream_read(&c, gaps[i], 100, 64, GOOD);
        assert(!m.arms && c.stream_gap == UINT8_MAX);
    }
    for (enum fault fault = WIDER_INSIDE; fault <= WIDER_BETWEEN; ++fault) {
        c = attach(&m);
        c.io.start_stream = start_stream;
        c.stream_gap = 1;
        stream_read(&c, 1, 100, 64, fault);
        assert(m.arms && c.stream_restarts == 1 && c.stream_gap == UINT8_MAX);
        assert(m.begins == m.stops && m.begins > 1);
        stream_read(&c, 2, 200, 64, GOOD);
        assert(!m.arms && c.stream_restarts == 1);
    }
}

static struct sci2_card adaptive(struct model *m, struct sci2_recovery *a) {
    struct sci2_card c = attach(m);
    c.io.start_stream = start_stream;
    c.recovery = a;
    return c;
}

/* Every call goes through the SPI model and compares every output byte,
 * including the prefix, the suffix after the stop and the reserved end. */
static void recover_stream(void) {
    struct model m;
    for (unsigned gap = 1; gap <= 7; ++gap) {
        for (enum fault f = WIDER_INSIDE; f <= WIDER_BETWEEN; ++f) {
            struct sci2_recovery a = {0};
            struct sci2_card c = adaptive(&m, &a);
            stream_read(&c, 2, 0, 1, GOOD);
            stream_read(&c, 2, 100, 147, f);
            unsigned exact = f == WIDER_BETWEEN ? 15 : 0;
            assert(a.first_gap_after == 1 + 8 + exact && a.stream_blocks == exact);
            assert(c.stream_gap == UINT8_MAX && c.stream_restarts == 1 && m.arms == 1);
            stream_read(&c, 2, 247, 255, GOOD);
            assert(!m.arms && !a.attempts);
            stream_read(&c, 2, 502, 16, GOOD);
            assert(!m.arms && !a.attempts);
            stream_read(&c, gap, UINT32_MAX - 31, 32, GOOD);
            assert(!m.arms && !a.attempts && m.sector == 0);
            stream_read(&c, gap, 518, 8, GOOD);
            assert(!m.arms && !a.attempts);
            stream_read(&c, gap, 526, 147, GOOD);
            assert(m.first_arm == 534 && c.stream_gap == gap);
            assert(a.attempts == 1 && a.recoveries == 1 && c.stream_restarts == 1);
            stream_read(&c, gap, 673, MAX, GOOD);
            assert(m.first_arm == 673 && !a.delay);
            assert(a.stream_blocks == exact + 139 + MAX);
            assert(a.read_blocks == 1 + 147 + 255 + 16 + 32 + 8 + 147 + MAX);
            stream_read(&c, gap, 3000, 147, WIDER_INSIDE);
            assert(c.stream_restarts == 2 && a.delay == 256 && !a.clean);
            assert(a.first_gap_after == 1 + 8 + exact);
        }
    }
}

static void unstable_stream(void) {
    struct model m;
    struct sci2_recovery a = {0};
    struct sci2_card c = adaptive(&m, &a);
    stream_read(&c, 0, 100, 147, GOOD); /* Never trained successfully. */
    stream_read(&c, 2, 247, MAX, GOOD);
    stream_read(&c, 2, 3000, 147, GOOD);
    assert(!m.arms && !a.stream_blocks && !a.attempts && !a.delay);

    a = (struct sci2_recovery){0};
    c = adaptive(&m, &a);
    stream_read(&c, 2, 100, 147, WIDER_INSIDE);
    stream_read(&c, 2, 247, 147, GOOD);
    assert(a.clean == 147);
    stream_read(&c, 128, 394, 147, GOOD);
    assert(reader.pio_blocks && !a.clean && !a.attempts);
    for (unsigned i = 0; i < 7; ++i) {
        unsigned wait = i < 5 ? 256u << i : 8192;
        assert(a.delay == wait);
        while (wait) {
            unsigned n = wait < MAX ? wait : MAX;
            stream_read(&c, 2, 100, n, GOOD);
            assert(!m.arms && a.attempts == i);
            wait -= n;
        }
        if (i & 1) {
            /* Prefix passed but spacing changed on the very next arm. */
            stream_read(&c, 2, 500, 147, WIDER_INSIDE);
            assert(m.arms == 1);
        } else {
            /* Nonuniform spacing in the new calibration itself. */
            stream_read(&c, UINT32_MAX, 500, 147, GOOD);
            assert(!m.arms);
        }
        assert(a.attempts == i + 1 && !a.clean && !a.recoveries);
        assert(c.stream_gap == UINT8_MAX);
    }
}

/* Enter at an eligible retrain. A bad prefix or a failed exact arm is
 * terminal, even when a later request could have supplied good data. */
static void recovery_fault(enum fault f, unsigned offset, enum sci2_result want) {
    struct model m = {.fault = f, .test_lba = 100 + offset, .gap = 2};
    struct sci2_recovery a = {.delay = 256, .clean = 256};
    struct sci2_card c = adaptive(&m, &a);
    c.stream_gap = UINT8_MAX;
    c.stream_restarts = 1;
    m.stream_card = &c;
    assert(sci2_read_stream(&reader, &c, 100, 147, output) == want);
    assert(a.attempts == 1 && !a.recoveries && !a.read_blocks && !a.stream_blocks);
    assert(c.stream_restarts == 1 && m.begins == (offset < 8 ? 1u : 2u));
    assert(!reader.pio_blocks && !reader.dma_retries);
}

/* Use the real command parser and token wait. Only a successful CMD12
 * leaves a timed-out read eligible for a bounded reread by the caller. */
static void read_timeouts(bool omit_r1) {
    enum { lba = 100, blocks = 256 };
    struct model m = {.gap = 2, .timeout_at = 2, .omit_r1 = omit_r1};
    struct sci2_card c = attach(&m);
    m.stream_card = &c;
    c.io.start_stream = start_stream;
    memset(output, 0xaa, blocks * 512 + 2);
    /* First train on eight blocks, then time out opening the stream. */
    assert(sci2_read_stream(&reader, &c, lba, blocks, output + 1) == SCI2_TIMEOUT);
    assert(m.begins == 2 && m.stops == 2 && m.starts == 1 && m.finishes == 1);
    assert(!m.selected && !m.moving && !m.streaming && !m.arms);
    assert(c.ready && !c.active && !c.poisoned && c.stream_gap == 2);
    assert(output[1] == value(lba, 0) && output[8 * 512 + 1] == 0xaa);
    /* Throw away the prefix and demand every byte of the original request. */
    memset(output + 1, 0xaa, blocks * 512);
    assert(sci2_read(&reader, &c, lba, blocks, output + 1) == SCI2_OK);
    assert(c.ready && !c.active && !c.poisoned && !m.selected && !m.moving && !m.streaming);
    assert(!m.arms && m.starts == m.finishes && m.starts > 1);
    assert(output[0] == 0xaa && output[blocks * 512 + 1] == 0xaa);
    for (unsigned i = 0; i < blocks * 512; ++i)
        assert(output[1 + i] == value(lba + i / 512, i % 512));

    m = (struct model){.timeout_at = 1, .omit_r1 = omit_r1, .fault = NO_STOP};
    c = attach(&m);
    assert(sci2_read(&reader, &c, lba, blocks, output) == SCI2_POISONED);
    assert(c.poisoned && !c.ready && !c.active && !m.selected);
    assert(sci2_read(&reader, &c, lba, blocks, output) == SCI2_POISONED);
    assert(m.begins == 1 && m.stops == 1 && !m.starts);

    /* CMD17 has no CMD12 to reestablish an idle card. */
    m = (struct model){.timeout_at = 1, .omit_r1 = omit_r1};
    c = attach(&m);
    assert(sci2_read_stream(&reader, &c, lba, 1, output) == SCI2_TIMEOUT);
    assert(!c.ready && !c.poisoned && !c.active && !m.selected);
    assert(sci2_read(&reader, &c, lba, 1, output) == SCI2_CARD);
    assert(m.begins == 1 && !m.stops && !m.starts);
}

static void stream_fault(enum fault fault, uint32_t offset, enum sci2_result want) {
    struct model m = {.gap = 1, .fault = fault, .test_lba = 100 + offset};
    struct sci2_card c = attach(&m);
    c.io.start_stream = start_stream;
    c.stream_gap = 1;
    m.stream_card = &c;
    assert(sci2_read_stream(&reader, &c, 100, 64, output + 1) == want);
    assert(m.begins == 1 && !c.stream_restarts && !reader.pio_blocks);
    if (want == SCI2_POISONED) {
        assert(c.poisoned && !c.ready && m.stops == (fault == NO_STOP));
        assert(sci2_read_stream(&reader, &c, 100, 64, output + 1) == SCI2_POISONED);
        assert(m.begins == 1 && m.stops == (fault == NO_STOP));
    } else {
        assert(m.arms && m.arms == m.finishes && m.stops == 1);
        assert(!c.active && !m.selected && !m.streaming && !m.moving);
    }
}

static void bad(enum fault fault, uint32_t offset, enum sci2_result want, unsigned stops) {
    struct model m = {.fault = fault, .test_lba = 100 + offset, .gap = 1};
    struct sci2_card c = attach(&m);
    assert(sci2_read(&reader, &c, 100, reader.burst_blocks * 3, output) == want);
    assert(m.starts == m.finishes && m.stops == stops && !reader.pio_blocks);
    if (want == SCI2_POISONED) {
        assert(c.poisoned && !c.ready);
        assert(sci2_read(&reader, &c, 0, 2, output) == SCI2_POISONED);
        assert(m.stops == stops);
    } else {
        assert(c.ready && !c.active && !m.selected && !m.moving);
    }
}

static void test_profile(unsigned n, size_t footprint, unsigned wide_limit) {
    struct model m = {0};
    struct sci2_card c = attach(&m);
    memset(arena, 0xa5, sizeof arena);
    size_t bytes = SCI2_SLOT_BYTES(n);
    assert(SCI2_WORKSPACE_BYTES(n) == footprint);
    assert(sci2_prepare(&reader, slots, bytes, n));
    assert(!sci2_prepare(&reader, slots, bytes - 1, n));
    assert(sci2_read(&reader, &c, 0, 1, output) == SCI2_ARGUMENT);
    assert(sci2_prepare(&reader, slots, bytes, n) && reader.burst_blocks == n);
    assert(sci2_read(&reader, &c, 0, 1, slots + bytes - 1) == SCI2_ARGUMENT);
    assert(sci2_read(&reader, &c, 0, 1, arena) == SCI2_ARGUMENT);
    assert(sci2_read(&reader, &c, 0, 1, &reader) == SCI2_ARGUMENT);
    assert(sci2_read(&reader, &c, 0, 0, output) == SCI2_ARGUMENT);
    assert(sci2_read(&reader, &c, UINT32_MAX, 2, output) == SCI2_RANGE);
    assert(sci2_read(&reader, &c, 0, UINT32_MAX, output) == SCI2_RANGE);
    assert(sci2_read_stream(&reader, &c, 0, 0, output) == SCI2_ARGUMENT);
    assert(sci2_read_stream(&reader, &c, UINT32_MAX, 2, output) == SCI2_RANGE);
    assert(sci2_read_stream(&reader, &c, 0, 64, slots) == SCI2_ARGUMENT);
    c.active = true;
    assert(sci2_read(&reader, &c, 0, 1, output) == SCI2_BUSY);
    struct sci2_media dev = {.reader = &reader, .card = &c};
    struct kui_media_ops media = sci2_read_only(&dev);
    assert(media.read(media.ctx, 0, SIZE_MAX, output) == -1 && dev.result == SCI2_RANGE);
    assert(!m.begins);
    good(7, 2048, 1, 0, 0);
    good(7, n * 3, 0, 0, 0);
    good(7, n * 2, UINT32_MAX, 0, 0);
    good(7, n + 1, 1, 1, 0);
    good(7, 2, 3, 0, 0);
    good(7, 1, 0, 1, 0);
    good(UINT32_MAX, 1, 0, 1, 0);
    good(UINT32_MAX - n, n + 1, 0, 1, 0);
    good(UINT32_MAX - 1, 2, 1, 2, 0);
    good(7, n * 2, 128, 0, n * 2);
    good(7, n * 2 + 1, 128, 1, n * 2);
    bad(BIT_FLIP, 0, SCI2_CRC, 2);
    bad(WRONG_CRC, 3 * n - 1, SCI2_CRC, 3);
    bad(BAD_TOKEN, 1, SCI2_TOKEN, 2);
    bad(NO_STOP, 0, SCI2_POISONED, 1);
    bad(NO_ARM, 0, SCI2_POISONED, 0);
    bad(NO_END, 0, SCI2_POISONED, 0);
    bad(SHORT_DMA, 0, SCI2_SHORT, 1);
    card_gaps(wide_limit);
    stream_profile(1, n);
    stream_profile(7, wide_limit);
    if (n == 2) {
        /* A 4 KiB cluster must be sufficient to retrain the BBA reader.
         * The verified prefix and the first new arm each need two sectors. */
        struct sci2_recovery a = {.delay = 256, .clean = 256};
        struct sci2_card ftp = adaptive(&m, &a);
        ftp.stream_gap = UINT8_MAX;
        stream_read(&ftp, 2, 100, 3, GOOD);
        assert(!a.attempts && !m.arms);
        stream_read(&ftp, 2, 200, 8, GOOD);
        assert(a.attempts == 1 && a.recoveries == 1 && m.first_arm == 202 && m.arms == 3);
    }
    if (n == 15) {
        read_timeouts(false);
        read_timeouts(true);
        stream_fallback();
        recover_stream();
        unstable_stream();
        recovery_fault(NO_ARM, 0, SCI2_POISONED);
        recovery_fault(NO_END, 0, SCI2_POISONED);
        recovery_fault(NO_STOP, 0, SCI2_POISONED);
        recovery_fault(SHORT_DMA, 0, SCI2_SHORT);
        recovery_fault(NO_EXCHANGE, 23, SCI2_POISONED);
        for (unsigned i = 0; i < 147; ++i) {
            recovery_fault(BIT_FLIP, i, SCI2_CRC);
            recovery_fault(WRONG_CRC, i, SCI2_CRC);
            recovery_fault(BAD_TOKEN, i, SCI2_TOKEN);
        }
        stream_fault(BIT_FLIP, 1, SCI2_CRC);
        stream_fault(BAD_RDR, 14, SCI2_CRC);
        stream_fault(BAD_RDR, 63, SCI2_CRC);
        stream_fault(BAD_TOKEN, 1, SCI2_TOKEN);
        stream_fault(BAD_TOKEN, 15, SCI2_TOKEN);
        stream_fault(NO_ARM, 0, SCI2_POISONED);
        stream_fault(NO_END, 0, SCI2_POISONED);
        stream_fault(NO_EXCHANGE, 0, SCI2_POISONED);
        stream_fault(SHORT_DMA, 0, SCI2_SHORT);
        stream_fault(NO_STOP, 0, SCI2_POISONED);
    }
    for (unsigned i = 0; i < 32; ++i) assert(arena[i] == 0xa5);
    for (size_t i = 32 + bytes; i < sizeof arena; ++i) assert(arena[i] == 0xa5);
    printf("SCI2 integrated SPI/DMA model passed, %u-block slots, %zu-byte workspace\n",
           n, footprint);
}

int main(void) {
    struct model m = {0};
    struct sci2_card c = attach(&m);
    assert(sci2_read(&reader, &c, 0, 1, output) == SCI2_ARGUMENT);
    assert(!sci2_prepare(NULL, slots, SCI2_SLOT_BYTES(2), 2));
    assert(!sci2_prepare(&reader, NULL, SCI2_SLOT_BYTES(2), 2));
    assert(!sci2_prepare(&reader, slots + 1, SCI2_SLOT_BYTES(2), 2));
    assert(!sci2_prepare(&reader, (uint8_t *)&reader, SCI2_SLOT_BYTES(2), 2));
    assert(!sci2_prepare(&reader, slots, SIZE_MAX, 1));
    assert(!sci2_prepare(&reader, slots, SIZE_MAX, 129));
    assert(!sci2_prepare(&reader, slots, SIZE_MAX, UINT32_MAX));
    test_profile(2, 2976, 2);
    test_profile(6, 7136, 6);
    test_profile(14, 15392, 13);
    test_profile(15, 16416, 14);
    test_profile(16, 17440, 15);
    test_profile(30, 31968, 29);
    test_profile(128, 133472, 64);
    /* A gap can change after a fast transfer in the same card session. */
    for (unsigned gap = 4; gap <= 7; ++gap) {
        struct sci2_card changing = attach(&m);
        dma_read(&changing, 64, 4096, 64, 1, 0);
        dma_read(&changing, 64, 4096, MAX, gap, 2);
        dma_read(&changing, 64, 4096, MAX, gap, 0);
    }
    failed_repair(WRONG_CRC, SCI2_CRC);
    failed_repair(BAD_TOKEN, SCI2_TOKEN);
    failed_repair(SHORT_DMA, SCI2_SHORT);
    return 0;
}
