/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by TacitusVox
 *
 * Scripted SPI peer. Check MOSI byte for byte, including the command CRC,
 * and allow arbitrary MISO bytes while CMD12 overlaps the next sector.
 */
#include "reader.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct peer {
    uint8_t tx[2048], rx[2048];
    unsigned size, pos, trailing, clocks, selections;
    bool selected, fast, busy, fail;
};

static bool select_card(void *ctx, bool selected) {
    struct peer *p = ctx;
    if (selected) {
        assert(!p->selected && p->clocks >= (p->fast ? 1u : 10u));
        ++p->selections;
        p->clocks = 0;
    } else if (p->selected) {
        assert(p->pos == p->size || p->fail);
    }
    p->selected = selected;
    return true;
}

static bool set_speed(void *ctx, bool fast) {
    struct peer *p = ctx;
    assert(!p->selected);
    if (fast)
        assert(p->trailing);
    p->fast = fast;
    return true;
}

static bool exchange(void *ctx, uint8_t tx, uint8_t *rx) {
    struct peer *p = ctx;
    assert(rx);
    if (!p->selected) {
        assert(tx == 0xff);
        ++p->clocks;
        if (p->selections)
            ++p->trailing;
        *rx = 0xff;
    } else if (p->fail) {
        return false;
    } else if (p->pos == p->size) {
        assert(tx == 0xff && p->busy);
        *rx = 0;
    } else {
        assert(tx == p->tx[p->pos]);
        *rx = p->rx[p->pos++];
    }
    return true;
}

static void byte(struct peer *p, uint8_t tx, uint8_t rx) {
    assert(p->size < sizeof p->tx);
    p->tx[p->size] = tx;
    p->rx[p->size++] = rx;
}

static void reply(struct peer *p, uint8_t b) {
    byte(p, 0xff, b);
}

static void cmd(struct peer *p, unsigned cmd, uint32_t arg, uint8_t r1) {
    /* Independent polynomial long division of all 40 command bits. */
    uint64_t frame = ((uint64_t)(0x40 | cmd) << 32) | arg;
    uint64_t bits = frame << 7;
    for (int i = 39; i >= 0; --i)
        if (bits & (UINT64_C(0x80) << i))
            bits ^= UINT64_C(0x89) << i;
    if (cmd != 12)
        reply(p, 0xff);
    for (int i = 4; i >= 0; --i)
        byte(p, frame >> (8 * i), cmd == 12 ? 0x34 : 0xff);
    byte(p, (bits << 1) | 1, 0xff);
    if (cmd == 12)
        reply(p, 0x04); /* stuff looks like a rejected command */
    reply(p, 0xff);
    reply(p, r1);
}

static void stop(struct peer *p) {
    cmd(p, 12, 0, 0);
    reply(p, 0);
    reply(p, 0);
    reply(p, 0xff);
}

static void data(struct peer *p, const uint8_t *buf, unsigned n, bool bad) {
    reply(p, 0xff);
    reply(p, 0xfe);
    uint16_t crc = 0;
    for (unsigned i = 0; i < n; ++i) {
        reply(p, buf[i]);
        crc ^= buf[i] << 8;
        for (unsigned j = 0; j < 8; ++j)
            crc = (crc << 1) ^ ((crc & 0x8000) ? 0x1021 : 0);
    }
    reply(p, crc >> 8);
    reply(p, crc ^ bad);
}

static const uint8_t xc[16] = { [0] = 0x40, [5] = 9, [7] = 63,
                                [8] = 255, [9] = 255 };
static const uint8_t sc[16] = { [5] = 10, [6] = 1, [7] = 0x35,
                                [8] = 0xc0, [9] = 2, [10] = 0x80 };

/* The port's bulk receive returns raw wire bytes, still bit-reversed. */
static bool receive(void *ctx, uint8_t *raw, uint32_t n) {
    for (uint32_t i = 0; i < n; ++i) {
        uint8_t b, r = 0;
        if (!exchange(ctx, 0xff, &b)) return false;
        for (unsigned bit = 0; bit < 8; ++bit) r |= ((b >> bit) & 1u) << (7 - bit);
        raw[i] = r;
    }
    return true;
}

static enum sci2_result init(struct peer *p, struct sci2_card *c, bool v2,
                             bool block, const uint8_t *csd, bool corrupt) {
    *p = (struct peer){0};
    struct sci2_io io = { .ctx = p, .select = select_card,
                          .fast = set_speed, .exchange = exchange, .receive = receive };
    cmd(p, 0, 0, 1);
    cmd(p, 8, 0x1aa, v2 ? 1 : 5);
    if (v2) {
        reply(p, 0); reply(p, 0); reply(p, 1); reply(p, 0xaa);
    }
    for (int idle = 1; idle >= 0; --idle) {
        cmd(p, 55, 0, 1);
        cmd(p, 41, v2 ? 0x40000000 : 0, idle);
    }
    cmd(p, 58, 0, 0);
    reply(p, block ? 0xc0 : 0x80); reply(p, 0xff); reply(p, 0x80); reply(p, 0);
    if (!block)
        cmd(p, 16, 512, 0);
    cmd(p, 59, 1, 0);
    cmd(p, 9, 0, 0);
    data(p, csd, 16, corrupt);
    enum sci2_result rc = sci2_card_init(c, &io);
    assert(!p->selected && p->trailing == 1);
    assert(c->ready == (rc == SCI2_OK) && p->fast == c->ready);
    return rc;
}

static void address_tests(void) {
    struct peer p;
    struct sci2_card c = {0};
    uint8_t src[512], dst[512];
    memset(src, 0xff, sizeof src);
    assert(sci2_read_pio(&c, 0, 1, dst) == SCI2_CARD);
    assert(init(&p, &c, true, true, xc, true) == SCI2_CRC);
    assert(init(&p, &c, true, true, sc, false) == SCI2_PROTOCOL);
    assert(init(&p, &c, true, true, xc, false) == SCI2_OK);
    assert(c.blocks == UINT64_C(1) << 32 && c.block_addressed);
    assert(sci2_begin(&c, UINT32_MAX, 2) == SCI2_RANGE);
    assert(sci2_begin(&c, 0, 0) == SCI2_ARGUMENT);
    assert(sci2_read_pio(&c, 0, 1, NULL) == SCI2_ARGUMENT);
    assert(p.selections == 1);
    cmd(&p, 17, UINT32_MAX, 0);
    data(&p, src, 512, false);
    assert(p.rx[p.size - 2] == 0x7f && p.rx[p.size - 1] == 0xa1);
    assert(sci2_read_pio(&c, UINT32_MAX, 1, dst) == SCI2_OK);
    assert(!memcmp(dst, src, 512) && !p.selected && p.trailing == 2);

    for (unsigned version = 1; version <= 2; ++version) {
        struct sci2_recovery old = {0};
        c.recovery = &old;
        c.wide_gap = true;
        c.stream_gap = 7;
        c.commands = c.stream_arms = c.stream_restarts = 3;
        assert(init(&p, &c, version == 2, false, sc, false) == SCI2_OK);
        assert(!c.wide_gap && !c.stream_gap && !c.recovery);
        assert(!c.commands && !c.stream_arms && !c.stream_restarts);
        assert(!c.block_addressed && c.blocks == 0x4d8u * 256);
        assert(sci2_read_pio(&c, c.blocks - 1, 2, dst) == SCI2_RANGE);
        cmd(&p, 17, 0x1234 * 512, 0);
        data(&p, src, 512, true);
        assert(sci2_read_pio(&c, 0x1234, 1, dst) == SCI2_CRC);
        assert(!p.selected && c.ready);
    }
}

static void stream_tests(void) {
    struct peer p;
    struct sci2_card c = {0};
    uint8_t src[1024], dst[1024];
    for (unsigned i = 0; i < sizeof src; ++i)
        src[i] = (uint8_t)(i ^ (i >> 3));
    for (unsigned bad = 0; bad <= 2; ++bad) {
        assert(init(&p, &c, true, true, xc, false) == SCI2_OK);
        cmd(&p, 18, 3, 0);
        data(&p, src, 512, bad == 1);
        if (bad != 1)
            data(&p, src + 512, 512, bad == 2);
        stop(&p);
        assert(sci2_read_pio(&c, 3, 2, dst) == (bad ? SCI2_CRC : SCI2_OK));
        if (!bad)
            assert(!memcmp(src, dst, sizeof src));
        assert(!p.selected && !c.active && c.ready && p.trailing == 2);
    }

    assert(init(&p, &c, true, true, xc, false) == SCI2_OK);
    cmd(&p, 18, 7, 0);
    reply(&p, 0x0d);
    stop(&p);
    assert(sci2_begin(&c, 7, 2) == SCI2_TOKEN);
    assert(c.ready && !c.active && !p.selected);
    cmd(&p, 18, 8, 0);
    reply(&p, 0xfe);
    assert(sci2_begin(&c, 8, 1) == SCI2_OK);
    assert(c.active && p.selected && p.pos == p.size);
    assert(sci2_read_pio(&c, 0, 1, dst) == SCI2_BUSY);
    assert(sci2_card_init(&c, &c.io) == SCI2_BUSY);
    stop(&p);
    assert(sci2_stop(&c) == SCI2_OK);
    assert(sci2_stop(&c) == SCI2_PROTOCOL);
    assert(!p.selected && p.trailing == 3);
}

static void failure_tests(void) {
    struct peer p;
    struct sci2_card c = {0};
    uint8_t dst[512];
    assert(init(&p, &c, true, true, xc, false) == SCI2_OK);
    cmd(&p, 17, 0, 8);
    assert(sci2_read_pio(&c, 0, 1, dst) == SCI2_CRC);
    cmd(&p, 17, 0, 0xff);
    for (unsigned i = 0; i < 7; ++i)
        reply(&p, 0xff);
    assert(sci2_read_pio(&c, 0, 1, dst) == SCI2_TIMEOUT);
    assert(!p.selected && !c.ready);

    for (unsigned fault = 0; fault < 3; ++fault) {
        struct sci2_card card = {0};
        assert(init(&p, &card, true, true, xc, false) == SCI2_OK);
        cmd(&p, 18, 0, 0);
        reply(&p, 0xfe);
        assert(sci2_begin(&card, 0, 2) == SCI2_OK);
        if (fault == 0)
            p.fail = true;
        else {
            cmd(&p, 12, 0, fault == 1 ? 4 : 0);
            p.busy = fault == 2;
        }
        assert(sci2_stop(&card) == SCI2_POISONED);
        assert(card.poisoned && !card.ready && !p.selected);
        assert(sci2_card_init(&card, &card.io) == SCI2_POISONED);
        assert(sci2_begin(&card, 0, 1) == SCI2_POISONED);
        assert(sci2_read_pio(&card, 0, 1, dst) == SCI2_POISONED);
        assert(p.selections == 2);
    }
}

int main(void) {
    address_tests();
    stream_tests();
    failure_tests();
    puts("SCI2 SD command and PIO tests passed");
    return 0;
}
