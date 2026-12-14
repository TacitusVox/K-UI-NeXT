/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by Michael Goers (TacitusVox)
 *
 * Read-only SD SPI, per SD Physical Layer Simplified Specification §§5,7.
 * Commands carry CRC7. Enable card-side checking with CMD59 and
 * verify data CRC16 locally, including the CSD.
 */
#include "sci2.h"

enum {
    CMD0 = 0, CMD8 = 8, CMD9 = 9, CMD12 = 12, CMD16 = 16,
    CMD17 = 17, CMD18 = 18, ACMD41 = 41, CMD55 = 55, CMD58 = 58, CMD59 = 59,
    IDLE = 1, ILLEGAL = 4, R1_CRC = 8,
    /* At most 400 kHz for initialization, 25 MHz for reads. Allow over
     * one second of CMD55/ACMD41 pairs and 100 ms for a read token. */
    INIT_PAIRS = 4096, POLL_BYTES = 327680
};

static enum sci2_result poison(struct sci2_card *c) {
    c->poisoned = true;
    c->ready = c->active = false;
    return SCI2_POISONED;
}

/* An exchange failure leaves clock/port ownership uncertain. Attempt only
 * to lift CS. In the normal case supply eight trailing clocks with CS high. */
static enum sci2_result release(struct sci2_card *c, enum sci2_result result) {
    uint8_t discard;
    if (!c->io.select(c->io.ctx, false) || result == SCI2_IO ||
        !c->io.exchange(c->io.ctx, 0xff, &discard))
        return poison(c);
    return result;
}

static bool recv_byte(struct sci2_card *c, uint8_t *b) {
    return c->io.exchange(c->io.ctx, 0xff, b);
}

/* Remainder aligned at bit 7, low bit reserved for the end bit. */
static uint8_t command_crc(const uint8_t *p) {
    uint8_t r = 0;
    for (unsigned i = 0; i < 5; ++i) {
        r ^= p[i];
        for (unsigned j = 0; j < 8; ++j)
            r = (uint8_t)((r << 1) ^ ((r & 0x80) ? 0x12 : 0));
    }
    return r | 1;
}

static enum sci2_result command(struct sci2_card *c, uint8_t cmd,
                                uint32_t arg, uint8_t *r1) {
    uint8_t p[6] = { 0x40 | cmd, arg >> 24, arg >> 16, arg >> 8, arg, 0 };
    uint8_t discard;
    p[5] = command_crc(p);
    /* CMD12 overlaps an in-flight data stream. Ignore MISO during the
     * packet and discard its following stuff byte, even if it looks like R1. */
    if (cmd != CMD12 && !recv_byte(c, &discard))
        return SCI2_IO;
    for (unsigned i = 0; i < sizeof p; ++i)
        if (!c->io.exchange(c->io.ctx, p[i], &discard))
            return SCI2_IO;
    if (cmd == CMD12 && !recv_byte(c, &discard))
        return SCI2_IO;
    for (unsigned i = 0; i <= 8; ++i) {
        if (!recv_byte(c, r1))
            return SCI2_IO;
        if (!(*r1 & 0x80))
            return (*r1 & R1_CRC) ? SCI2_CRC : SCI2_OK;
    }
    return SCI2_TIMEOUT;
}

static enum sci2_result expect(struct sci2_card *c, uint8_t cmd,
                               uint32_t arg, uint8_t want) {
    uint8_t r1;
    enum sci2_result rc = command(c, cmd, arg, &r1);
    if (rc != SCI2_OK)
        return rc;
    return r1 == want ? SCI2_OK : SCI2_CARD;
}

static enum sci2_result token(struct sci2_card *c) {
    uint8_t b;
    for (unsigned i = 0; i < POLL_BYTES; ++i) {
        if (!recv_byte(c, &b))
            return SCI2_IO;
        if (b != 0xff)
            return b == 0xfe ? SCI2_OK : SCI2_TOKEN;
    }
    return SCI2_TIMEOUT;
}

/* Consume exactly the data and both CRC bytes after a start token. */
static enum sci2_result payload(struct sci2_card *c, uint8_t *out, unsigned n) {
    uint16_t crc = 0;
    uint8_t hi, lo;
    for (unsigned i = 0; i < n; ++i) {
        if (!recv_byte(c, &out[i]))
            return SCI2_IO;
        /* Fold one byte with polynomial x^16 + x^12 + x^5 + 1. */
        unsigned x = (crc >> 8) ^ out[i];
        x ^= x >> 4;
        crc = (uint16_t)((crc << 8) ^ (x << 12) ^ (x << 5) ^ x);
    }
    if (!recv_byte(c, &hi) || !recv_byte(c, &lo))
        return SCI2_IO;
    return crc == ((hi << 8) | lo) ? SCI2_OK : SCI2_CRC;
}

static enum sci2_result capacity(struct sci2_card *c) {
    uint8_t csd[16];
    enum sci2_result rc = expect(c, CMD9, 0, 0);
    if (rc == SCI2_OK)
        rc = token(c);
    if (rc == SCI2_OK)
        rc = payload(c, csd, sizeof csd);
    if (rc != SCI2_OK)
        return rc;

    unsigned version = csd[0] >> 6, len = csd[5] & 15;
    if (version == 1 && c->block_addressed && len == 9) {
        /* C_SIZE [69:48]. The largest card has exactly 2^32 sectors. */
        uint32_t size = ((csd[7] & 63u) << 16) | (csd[8] << 8) | csd[9];
        c->blocks = (uint64_t)(size + 1) << 10;
    } else if (version == 0 && !c->block_addressed && len >= 9 && len <= 11) {
        /* C_SIZE [73:62], C_SIZE_MULT [49:47], READ_BL_LEN [83:80]. */
        unsigned size = ((csd[6] & 3u) << 10) | (csd[7] << 2) | (csd[8] >> 6);
        unsigned mult = ((csd[9] & 3u) << 1) | (csd[10] >> 7);
        c->blocks = (uint64_t)(size + 1) << (mult + 2 + len - 9);
    } else {
        return SCI2_PROTOCOL;
    }
    return SCI2_OK;
}

static enum sci2_result response32(struct sci2_card *c, uint32_t *value) {
    uint8_t b;
    *value = 0;
    for (unsigned i = 0; i < 4; ++i) {
        if (!recv_byte(c, &b))
            return SCI2_IO;
        *value = (*value << 8) | b;
    }
    return SCI2_OK;
}

static enum sci2_result identify(struct sci2_card *c) {
    uint8_t r1;
    uint32_t value;
    enum sci2_result rc = expect(c, CMD0, 0, IDLE);
    if (rc == SCI2_OK)
        rc = command(c, CMD8, 0x1aa, &r1);
    if (rc != SCI2_OK)
        return rc;

    bool v2 = r1 == IDLE;
    if (v2) {
        rc = response32(c, &value);
        if (rc != SCI2_OK)
            return rc;
        if ((value & 0xfff) != 0x1aa)
            return SCI2_PROTOCOL;
    } else if (r1 != (IDLE | ILLEGAL)) {
        return SCI2_CARD;
    }

    for (unsigned i = 0; i < INIT_PAIRS; ++i) {
        rc = command(c, CMD55, 0, &r1);
        if (rc != SCI2_OK)
            return rc;
        if (r1 > IDLE)
            return SCI2_CARD;
        rc = command(c, ACMD41, v2 ? 0x40000000u : 0, &r1);
        if (rc != SCI2_OK)
            return rc;
        if (r1 != IDLE)
            break;
    }
    if (r1)
        return r1 == IDLE ? SCI2_TIMEOUT : SCI2_CARD;

    rc = expect(c, CMD58, 0, 0);
    if (rc == SCI2_OK)
        rc = response32(c, &value);
    if (rc != SCI2_OK)
        return rc;
    /* OCR must indicate power-up complete and support for 3.3 V. */
    if (!(value & 0x80000000u) || !(value & 0x00300000u))
        return SCI2_CARD;
    c->block_addressed = v2 && (value & 0x40000000u);
    if (!c->block_addressed) {
        rc = expect(c, CMD16, 512, 0);
        if (rc != SCI2_OK)
            return rc;
    }
    rc = expect(c, CMD59, 1, 0);
    return rc == SCI2_OK ? capacity(c) : rc;
}

enum sci2_result sci2_card_init(struct sci2_card *c, const struct sci2_io *io) {
    if (!c || !io || !io->exchange || !io->select || !io->fast)
        return SCI2_ARGUMENT;
    if (c->poisoned)
        return SCI2_POISONED;
    if (c->active)
        return SCI2_BUSY;
    *c = (struct sci2_card){ .io = *io };
    if (!io->select(io->ctx, false) || !io->fast(io->ctx, false))
        return poison(c);
    uint8_t discard;
    for (unsigned i = 0; i < 10; ++i)
        if (!recv_byte(c, &discard))
            return poison(c);
    if (!io->select(io->ctx, true))
        return poison(c);
    enum sci2_result rc = release(c, identify(c));
    if (rc != SCI2_OK)
        return rc;
    if (!io->fast(io->ctx, true))
        return poison(c);
    c->ready = true;
    return SCI2_OK;
}

enum sci2_result sci2_stop(struct sci2_card *c) {
    if (!c)
        return SCI2_ARGUMENT;
    if (c->poisoned)
        return SCI2_POISONED;
    if (!c->active)
        return SCI2_PROTOCOL;
    enum sci2_result rc = expect(c, CMD12, 0, 0);
    if (rc == SCI2_OK) {
        rc = SCI2_TIMEOUT;
        for (unsigned i = 0; i < POLL_BYTES; ++i) {
            uint8_t b;
            if (!recv_byte(c, &b)) {
                rc = SCI2_IO;
                break;
            }
            if (b == 0xff) {
                rc = SCI2_OK;
                break;
            }
        }
    }
    c->active = false;
    return release(c, rc) == SCI2_OK ? SCI2_OK : poison(c);
}

static enum sci2_result close_read(struct sci2_card *c, enum sci2_result rc) {
    if (rc == SCI2_IO)
        return release(c, rc);
    if (c->active) {
        enum sci2_result stop = sci2_stop(c);
        return stop == SCI2_OK ? rc : stop;
    }
    if (rc == SCI2_TIMEOUT || rc == SCI2_TOKEN)
        c->ready = false;
    return release(c, rc);
}

static enum sci2_result open_read(struct sci2_card *c, uint32_t lba,
                                  uint32_t count, bool multi) {
    if (!c || !count)
        return SCI2_ARGUMENT;
    if (c->poisoned)
        return SCI2_POISONED;
    if (c->active)
        return SCI2_BUSY;
    if (!c->ready)
        return SCI2_CARD;
    uint64_t end = (uint64_t)lba + count;
    if (end > c->blocks || (!c->block_addressed && end > (1u << 23)))
        return SCI2_RANGE;
    if (!c->io.select(c->io.ctx, true))
        return poison(c);
    uint32_t arg = c->block_addressed ? lba : lba << 9;
    ++c->commands;
    enum sci2_result rc = expect(c, multi ? CMD18 : CMD17, arg, 0);
    /* A missing R1 leaves acceptance of CMD18 unknown. */
    c->active = multi && (rc == SCI2_OK || rc == SCI2_TIMEOUT);
    if (rc == SCI2_OK)
        rc = token(c);
    return rc == SCI2_OK ? SCI2_OK : close_read(c, rc);
}

enum sci2_result sci2_begin(struct sci2_card *c, uint32_t lba, uint32_t count) {
    return open_read(c, lba, count, true);
}

enum sci2_result sci2_read_pio(struct sci2_card *c, uint32_t lba,
                               uint32_t count, void *out) {
    if (!out)
        return SCI2_ARGUMENT;
#if SIZE_MAX / 512 < UINT32_MAX
    if (count > SIZE_MAX / 512)
        return SCI2_RANGE;
#endif
    enum sci2_result rc = open_read(c, lba, count, count > 1);
    if (rc != SCI2_OK)
        return rc;
    uint8_t *dst = out;
    for (;;) {
        rc = payload(c, dst, 512);
        if (rc != SCI2_OK || --count == 0)
            break;
        dst += 512;
        rc = token(c);
        if (rc != SCI2_OK)
            break;
    }
    return close_read(c, rc);
}
