/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by TacitusVox
 *
 * SD SPI, per SD Physical Layer Simplified Specification §§5,7.
 * Commands carry CRC7. Enable card-side checking with CMD59 and
 * verify data CRC16 locally, including the CSD.
 */
#include "writer.h"
#include "kui/target.h"
#include "reader.h"
#include <stddef.h>

enum {
    CMD0 = 0, CMD8 = 8, CMD9 = 9, CMD12 = 12, CMD13 = 13, CMD16 = 16,
    CMD17 = 17, CMD18 = 18, ACMD23 = 23, CMD24 = 24, CMD25 = 25,
    ACMD41 = 41, CMD55 = 55, CMD58 = 58, CMD59 = 59,
    IDLE = 1, ILLEGAL = 4, R1_CRC = 8,
    /* At most 400 kHz for initialization, 25 MHz for reads. Allow over
     * one second of CMD55/ACMD41 pairs and 100 ms for a read token. */
    INIT_PAIRS = 4096, POLL_BYTES = 327680,
    /* More than 500 ms at 12.5 Mbit/s. A stalled card cannot hold us forever. */
    PROGRAM_POLLS = 1u << 20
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

/* Fold one byte with polynomial x^16 + x^12 + x^5 + 1. */
static uint16_t fold(uint16_t crc, uint8_t byte) {
    unsigned x = (crc >> 8) ^ byte;
    x ^= x >> 4;
    return (uint16_t)((crc << 8) ^ (x << 12) ^ (x << 5) ^ x);
}

/* Consume exactly the data and both CRC bytes after a start token. */
static enum sci2_result payload(struct sci2_card *c, uint8_t *out, unsigned n) {
    uint16_t crc = 0;
    uint8_t hi, lo;
    for (unsigned i = 0; i < n; ++i) {
        if (!recv_byte(c, &out[i]))
            return SCI2_IO;
        crc = fold(crc, out[i]);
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

static enum sci2_result writable(const struct sci2_card *c) {
    if (!c) return SCI2_ARGUMENT;
    if (c->poisoned) return SCI2_POISONED;
    if (c->active) return SCI2_BUSY;
    if (!c->ready) return SCI2_CARD;
    return c->io.select && c->io.exchange ? SCI2_OK : SCI2_ARGUMENT;
}

enum wait_point { WAIT_COMMAND, WAIT_DATA, WAIT_PREVIEW_DATA, WAIT_STOP };

static enum sci2_result poll_ready(struct sci2_card *c, struct sci2_writer *w,
                                   enum wait_point point) {
    if ((point == WAIT_DATA || point == WAIT_PREVIEW_DATA) && w->poll) {
        /* One continuous polling window. A callback timeout poisons the
         * port, so a second poll or command is never safe. Keep the normal
         * limit on rejections, stops, syncs and every other writer. */
        uint32_t limit = point == WAIT_PREVIEW_DATA ? 2u * PROGRAM_POLLS : PROGRAM_POLLS;
        uint32_t busy = UINT32_MAX;
        ++w->poll_calls;
        enum sci2_result rc = w->poll(c->io.ctx, limit, &busy);
        if (busy <= limit) w->busy_bytes += busy;
        if (rc != SCI2_OK || busy >= limit) return SCI2_POISONED;
        if (busy >= PROGRAM_POLLS) w->late_ready = true;
        return SCI2_OK;
    }
    /* A stop token may precede the assertion of busy by up to one byte.
     * Never send a command into that gap, or into a card still programming. */
    for (unsigned i = 0; i < PROGRAM_POLLS; ++i) {
        uint8_t b;
        if (!recv_byte(c, &b)) return SCI2_IO;
        if (b == 0xff) {
            if (i || point != WAIT_STOP) return SCI2_OK;
        } else if (w) ++w->busy_bytes;
    }
    return SCI2_POISONED;
}

static enum sci2_result wait_ready(struct sci2_card *c, struct sci2_writer *w,
                                   enum wait_point point) {
    if (!w || !w->ticks) return poll_ready(c, w, point);
    uint32_t before = w->ticks();
    enum sci2_result rc = poll_ready(c, w, point);
    uint32_t elapsed = w->ticks() - before;
    w->ready_ticks += elapsed;
    if (elapsed > w->max_ready_ticks) w->max_ready_ticks = elapsed;
    ++w->ready_calls;
    if (w->slow_threshold && elapsed >= w->slow_threshold) {
        ++w->slow_calls;
        w->slow_ticks += elapsed;
    }
    return rc;
}

/* A data response indicates acceptance, not successful programming.
 * Both bytes of R2 must be clean, including write-protect and ECC flags. */
static enum sci2_result card_status(struct sci2_card *c) {
    uint8_t r1, r2;
    enum sci2_result rc = command(c, CMD13, 0, &r1);
    if (rc != SCI2_OK && rc != SCI2_CRC) return rc;
    if (!recv_byte(c, &r2)) return SCI2_IO;
    if (rc != SCI2_OK) return rc;
    return (r1 || r2) ? SCI2_CARD : SCI2_OK;
}

static enum sci2_result close_write(struct sci2_card *c, enum sci2_result rc) {
    if (c->poisoned) return SCI2_POISONED; /* DMA ownership uncertain. */
    c->active = false;
    if (rc != SCI2_OK) c->ready = false;
    /* An unconfirmed write leaves the card at an unknown byte position.
     * Raise CS without sending further bytes, and prohibit reuse. */
    return release(c, rc == SCI2_POISONED ? SCI2_IO : rc);
}

enum sci2_result sci2_sync(struct sci2_card *c) {
    enum sci2_result rc = writable(c);
    if (rc != SCI2_OK) return rc;
    if (!c->io.select(c->io.ctx, true)) return poison(c);
    c->active = true;
    rc = wait_ready(c, NULL, WAIT_COMMAND);
    if (rc == SCI2_OK) rc = card_status(c);
    return close_write(c, rc);
}

static inline uint8_t reverse_byte(unsigned b) {
    b = ((b & 0x55u) << 1) | ((b >> 1) & 0x55u);
    b = ((b & 0x33u) << 2) | ((b >> 2) & 0x33u);
    return (uint8_t)((b << 4) | (b >> 4));
}

static uint16_t frame_bytes(const uint8_t *src, uint8_t *wire,
                             const uint16_t *table, const uint8_t *reverse) {
    uint16_t crc = 0;
    for (unsigned i = 0; i < 512; ++i) {
        unsigned b = src[i];
        crc = (uint16_t)((crc << 8) ^ table[(crc >> 8) ^ b]);
        wire[i] = reverse[b];
    }
    return crc;
}

/* The SCI shifts low bit first. Form the wire bytes and the SD-order
 * checksum from each logical byte in one pass, also for unaligned input.
 * Only the 512 data bytes contribute to CRC16 in either DMA mode. */
static uint16_t prepare_tx(struct sci2_writer *w, unsigned slot,
                           const uint8_t *src, uint8_t start_token) {
    uint8_t *wire = w->wire[slot];
    if (w->frame) *wire++ = reverse_byte(start_token);
    uint16_t crc = 0;
    const struct sci2_reader *r = w->tables;
    if (r) {
        crc = frame_bytes(src, wire, r->crc, r->reverse);
    } else {
        for (unsigned i = 0; i < 512; ++i) {
            unsigned b = src[i];
            crc = fold(crc, b);
            wire[i] = reverse_byte(b);
        }
    }
    if (w->frame) {
        wire[512] = reverse_byte(crc >> 8);
        wire[513] = reverse_byte((uint8_t)crc);
    }
    return crc;
}

static bool send_byte(struct sci2_card *c, uint8_t value) {
    uint8_t discard;
    return c->io.exchange(c->io.ctx, value, &discard);
}

/* SD Physical Layer §7.3.3.1. An explicit block rejection during CMD25
 * requires CMD12. The 0xfd stop token is for ordinary completion only. */
static enum sci2_result accept_block(struct sci2_card *c, struct sci2_writer *w,
                                     bool multi, uint8_t reply) {
    /* The first byte from finish_reply counts toward the same 16-byte
     * response bound, even if it was fill. */
    for (unsigned i = w->finish_reply != NULL; reply == 0xff; ++i) {
        if (i >= 16) return SCI2_POISONED;
        if (!recv_byte(c, &reply)) return SCI2_IO;
    }
    reply &= 0x1fu;
    if (reply != 5 && reply != 0x0b && reply != 0x0d) return SCI2_POISONED;
    enum wait_point point = reply == 5 && w->preview_wait ? WAIT_PREVIEW_DATA : WAIT_DATA;
    enum sci2_result rc = wait_ready(c, w, point);
    if (rc != SCI2_OK) return rc;
    if (reply == 5) {
        ++w->blocks;
        return SCI2_OK;
    }
    if (multi) {
        rc = expect(c, CMD12, 0, 0);
        if (rc != SCI2_OK) return SCI2_POISONED;
        rc = wait_ready(c, w, WAIT_COMMAND);
        if (rc != SCI2_OK) return rc;
    }
    return reply == 0x0b ? SCI2_CRC : SCI2_TOKEN;
}

static enum sci2_result send_blocks(struct sci2_writer *w, struct sci2_card *c,
                                    uint32_t count, const uint8_t *src) {
    bool multi = count > 1;
    uint8_t start_token = multi ? 0xfc : 0xfe;
    bool (*start)(void *, const uint8_t *) = w->frame ? w->frame : w->start;
    uint16_t crc[2] = {0};
    if (start && w->pipeline) crc[0] = prepare_tx(w, 0, src, start_token);
    for (unsigned slot = 0; count; --count, src += 512, slot ^= 1) {
        uint8_t reply = 0xff;
        if (start && !w->pipeline) crc[slot] = prepare_tx(w, slot, src, start_token);
        if (!w->frame && !send_byte(c, start_token)) return SCI2_IO;
        if (start) {
            if (!start(c->io.ctx, w->wire[slot])) return poison(c);
            /* Never touch the active slot or submit a second transfer
             * before the current sector has been acknowledged. */
            bool prepared = true;
            if (w->pipeline && count > 1) {
                unsigned next = slot ^ 1;
                crc[next] = prepare_tx(w, next, src + 512, start_token);
                if (w->prepare) prepared = w->prepare(c->io.ctx, w->wire[next]);
            }
            if (prepared && w->pipeline && w->frame && c->on_dma)
                c->on_dma(c->arg, 0);
            if (prepared && w->finish_reply) {
                ++w->reply_calls;
                if (w->finish_reply(c->io.ctx, &reply) != SCI2_OK) return poison(c);
            } else {
                /* Drain DMA without clocking a response after a prepare failure. */
                if (w->finish(c->io.ctx) != SCI2_OK || !prepared) return poison(c);
            }
        } else {
            crc[slot] = 0;
            for (unsigned i = 0; i < 512; ++i) {
                uint8_t byte = src[i];
                if (!send_byte(c, byte)) return SCI2_IO;
                crc[slot] = fold(crc[slot], byte);
            }
        }
        if (!w->frame && (!send_byte(c, crc[slot] >> 8) ||
                          !send_byte(c, (uint8_t)crc[slot]))) return SCI2_IO;
        enum sci2_result rc = accept_block(c, w, multi, reply);
        if (rc != SCI2_OK) return rc;
    }
    if (!multi) return SCI2_OK;
    if (!send_byte(c, 0xfd)) return SCI2_IO;
    return wait_ready(c, w, WAIT_STOP);
}

/* Only an unambiguous illegal command permits proceeding without the hint.
 * A lost response leaves it unclear which command the card expects next. */
static enum sci2_result preerase(struct sci2_card *c, struct sci2_writer *w,
                                 uint32_t count) {
    uint8_t r1;
    enum sci2_result rc = command(c, CMD55, 0, &r1);
    if (rc == SCI2_OK && !r1) rc = command(c, ACMD23, count, &r1);
    if (rc == SCI2_TIMEOUT) return SCI2_POISONED;
    if (rc != SCI2_OK) return rc;
    if (r1 == ILLEGAL) w->unsupported = 1;
    else if (r1) return SCI2_CARD;
    else ++w->hints;
    return SCI2_OK;
}

/* Cached and uncached SH-4 aliases of the same RAM must compare equal. */
static uintptr_t ram_address(const void *ptr) {
    uintptr_t addr = (uintptr_t)ptr;
#ifdef KUI_SH_COMPILER
    if ((addr & 0xdf000000u) == 0x8c000000u) addr &= 0x1fffffffu;
#endif
    return addr;
}

static bool overlaps(const void *a, size_t na, const void *b, size_t nb) {
    uintptr_t x = ram_address(a), y = ram_address(b);
    return x <= y ? y - x < na : x - y < nb;
}

enum sci2_result sci2_write(struct sci2_writer *w, struct sci2_card *c,
                            uint32_t lba, uint32_t count, const void *src) {
    if (!w || !src || !count || (uintptr_t)w % _Alignof(struct sci2_writer))
        return SCI2_ARGUMENT;
    enum sci2_result rc = writable(c);
    if (rc != SCI2_OK) return rc;
    uint64_t end = (uint64_t)lba + count;
    uint64_t limit = c->block_addressed ? (UINT64_C(1) << 32) : (UINT64_C(1) << 23);
    if (end > c->blocks || end > limit || count > UINT32_MAX / 512u ||
        (uintptr_t)src > UINTPTR_MAX - count * 512u)
        return SCI2_RANGE;
    if (overlaps(w, sizeof *w, c, sizeof *c) ||
        overlaps(src, count * 512u, w, sizeof *w) ||
        overlaps(src, count * 512u, c, sizeof *c) ||
        (w->start && w->frame) || ((w->start || w->frame) != (w->finish != NULL)) ||
        ((w->finish_reply || w->poll) && !w->frame) ||
        (w->prepare && (!w->frame || !w->pipeline)))
        return SCI2_ARGUMENT;

    if (!c->io.select(c->io.ctx, true)) return poison(c);
    c->active = true;
    rc = wait_ready(c, w, WAIT_COMMAND);
    /* The byte-count check above also bounds count to ACMD23's 23 bits.
     * Always hint exactly this CMD25, never round up or span requests. */
    if (rc == SCI2_OK && count > 1 && w->preerase && !w->unsupported)
        rc = preerase(c, w, count);
    if (rc == SCI2_OK) {
        if (count == 1) ++w->singles;
        else ++w->multis;
        uint32_t arg = c->block_addressed ? lba : lba << 9;
        rc = expect(c, count == 1 ? CMD24 : CMD25, arg, 0);
        /* Lost R1 leaves acceptance of the command unknown. */
        if (rc == SCI2_TIMEOUT) rc = SCI2_POISONED;
    }
    if (rc == SCI2_OK) rc = wait_ready(c, w, WAIT_COMMAND);
    if (rc == SCI2_OK) rc = send_blocks(w, c, count, src);
    if (rc == SCI2_OK) rc = card_status(c);
    return close_write(c, rc);
}
