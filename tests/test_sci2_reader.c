/* SPDX-License-Identifier: GPL-3.0-only
 * Model a selected SPI card across the byte / continuous receive boundary.
 * Card tests separately check command CRC and identification.
 */
#include "media.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { N = SCI2_BURST_BLOCKS, MAX = 2048 };
static struct sci2_reader reader;
static uint8_t output[MAX * 512 + 2];

enum fault { GOOD, BIT_FLIP, WRONG_CRC, BAD_TOKEN, NO_STOP, NO_ARM, NO_END, SHORT_DMA };
struct model {
    uint32_t sector, arg, left, index, gap, fill, size, test_lba;
    unsigned begins, stops, starts, finishes, cmd, response;
    bool selected, streaming, moving, check_overlap;
    uint8_t *wire, *last;
    uint16_t crc;
    enum fault fault;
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
            m->fill = 1;
            *rx = 0;
        }
    } else if (m->streaming) *rx = next(m);
    return true;
}

static bool start(void *ctx, uint8_t *wire, uint32_t size) {
    struct model *m = ctx;
    assert(m->selected && m->streaming && !m->moving && m->index == 1);
    assert(wire != m->last && !((uintptr_t)wire % 32) && !(size % 32));
    assert(size <= sizeof reader.slots[0] && size >= 1028);
    if (m->fault == NO_ARM) return false;
    ++m->starts;
    m->moving = true;
    m->wire = wire;
    m->size = size;
    return true;
}

static enum sci2_result finish(void *ctx) {
    struct model *m = ctx;
    assert(m->moving && m->selected);
    ++m->finishes;
    if (m->fault == NO_END) return SCI2_POISONED;
    m->moving = false;
    if (m->fault == SHORT_DMA) return SCI2_SHORT;
    if (m->check_overlap && m->finishes == 2)
        assert(output[1] == value(7, 0) && output[N * 512] == value(6 + N, 511));
    /* No bytes in the current capture exist until finish. */
    for (uint32_t i = 0; i < m->size; ++i) {
        uint8_t b = next(m), raw = 0;
        for (unsigned bit = 0; bit < 8; ++bit) raw |= ((b >> bit) & 1u) << (7 - bit);
        m->wire[i] = raw;
    }
    (void)next(m);
    (void)next(m);
    m->last = m->wire;
    return SCI2_OK;
}

static struct sci2_card attach(struct model *m) {
    struct sci2_card c = {.io = {.ctx = m, .select = select_card, .exchange = byte,
                                .start = start, .finish = finish},
                          .ready = true, .block_addressed = true,
                          .blocks = UINT64_C(1) << 32};
    return c;
}

static void good(uint32_t lba, uint32_t n, unsigned gap, unsigned pio) {
    struct model m = {.gap = gap, .check_overlap = lba == 7 && !pio};
    struct sci2_card c = attach(&m);
    assert(n <= MAX);
    memset(output, 0xaa, sizeof output);
    struct sci2_media dev = {.reader = &reader, .card = &c};
    struct kui_media_ops media = sci2_read_only(&dev);
    assert(!media.write && !media.sync && media.blocks(media.ctx) == c.blocks);
    assert(media.read(media.ctx, lba, n, output + 1) == 0 && dev.result == SCI2_OK);
    assert(!c.poisoned && c.ready && !c.active && !m.moving && !m.selected && !m.streaming);
    assert(m.starts == m.finishes && reader.bursts == m.starts && reader.pio_blocks == pio);
    assert(output[0] == 0xaa && output[n * 512 + 1] == 0xaa);
    for (uint32_t i = 0; i < n * 512; ++i)
        assert(output[1 + i] == value(lba + i / 512, i % 512));
}

static void bad(enum fault fault, uint32_t offset, enum sci2_result want, unsigned stops) {
    struct model m = {.fault = fault, .test_lba = 100 + offset, .gap = 1};
    struct sci2_card c = attach(&m);
    assert(sci2_read(&reader, &c, 100, N * 3, output) == want);
    assert(m.starts == m.finishes && m.stops == stops && !reader.pio_blocks);
    if (want == SCI2_POISONED) {
        assert(c.poisoned && !c.ready);
        assert(sci2_read(&reader, &c, 0, 2, output) == SCI2_POISONED);
        assert(m.stops == stops);
    } else {
        assert(c.ready && !c.active && !m.selected && !m.moving);
    }
}

int main(void) {
    struct model m = {0};
    struct sci2_card c = attach(&m);
    assert(sci2_read(&reader, &c, 0, 1, output) == SCI2_ARGUMENT);
    sci2_prepare(&reader);
    assert(sci2_read(&reader, &c, 0, 0, output) == SCI2_ARGUMENT);
    assert(sci2_read(&reader, &c, UINT32_MAX, 2, output) == SCI2_RANGE);
    assert(sci2_read(&reader, &c, 0, UINT32_MAX, output) == SCI2_RANGE);
    c.active = true;
    assert(sci2_read(&reader, &c, 0, 1, output) == SCI2_BUSY);
    struct sci2_media dev = {.reader = &reader, .card = &c};
    struct kui_media_ops media = sci2_read_only(&dev);
    assert(media.read(media.ctx, 0, SIZE_MAX, output) == -1 && dev.result == SCI2_RANGE);
    assert(!m.begins);
    good(7, 2048, 1, 0);
    good(7, N * 3, 0, 0);
    good(7, N * 2, UINT32_MAX, 0);
    good(7, N + 1, 1, 1);
    good(7, 2, 3, 0);
    good(7, 1, 0, 1);
    good(UINT32_MAX, 1, 0, 1);
    good(UINT32_MAX - N, N + 1, 0, 1);
    good(UINT32_MAX - 1, 2, 1, 2);
    good(7, N * 2, 128, N * 2);
    bad(BIT_FLIP, 0, SCI2_CRC, 2);
    bad(WRONG_CRC, 3 * N - 1, SCI2_CRC, 3);
    bad(BAD_TOKEN, 1, SCI2_TOKEN, 2);
    bad(NO_STOP, 0, SCI2_POISONED, 1);
    bad(NO_ARM, 0, SCI2_POISONED, 0);
    bad(NO_END, 0, SCI2_POISONED, 0);
    bad(SHORT_DMA, 0, SCI2_SHORT, 1);
    printf("SCI2 integrated SPI/DMA model passed, %u-block slots, %zu-byte reader\n",
           N, sizeof reader);
    return 0;
}
