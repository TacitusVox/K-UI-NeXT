/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by TacitusVox
 *
 * The original SCI microSD calls on top of SCI2. See compat.h.
 */
#include "compat.h"
#include "reader.h"
#include "writer.h"
#include "kui/target.h"

#if defined(KUI_ON_CONSOLE) && !defined(KUI_SCI2_COMPAT_TEST)
#include "sh4.h"
static struct sci2_sh4 native;
static bool native_open(void *ctx, struct sci2_io *out) { return sci2_sh4_open(ctx, out); }
static bool native_close(void *ctx) { return sci2_sh4_close(ctx); }
static const char *native_fault(void *ctx) {
    const struct sci2_sh4 *p = ctx;
    return p->fault;
}
static const struct kui_sci2_sd_port default_port = {
    &native, native_open, native_close, native_fault
};
#define DEFAULT_PORT (&default_port)
#else
#define DEFAULT_PORT ((const struct kui_sci2_sd_port *)0)
#endif

/* 100 ms of fill at 12.5 Mbit/s, the bound SCI2 uses for a read token. */
enum { TOKEN_BYTES = 327680 };

static struct {
    const struct kui_sci2_sd_port *port;
    struct sci2_io io;
    struct sci2_card card;
    struct sci2_reader reader;
    struct sci2_writer writer;
    uint8_t *slots;
    size_t slot_bytes;
    uint32_t slot_blocks;
    const char *problem;
    enum sci2_result last;
    bool acquired, fault, quarantined, dma;
} s;

static const struct kui_sci2_sd_port *port(void) {
    return s.port ? s.port : DEFAULT_PORT;
}

static void note(const char *reason) {
    if (!s.problem) s.problem = reason;
    s.fault = true;
}

/* A poisoned card or port is never reopened. Everything else only costs
 * the caller a new init. */
static enum kui_loader_sd_result map(struct kui_loader_sd *card, enum sci2_result rc) {
    s.last = rc;
    if (s.card.poisoned || rc == SCI2_POISONED) {
        s.quarantined = true;
        note("SCI2 poisoned");
        if (card) card->ready = false;
        return KUI_LOADER_SD_TIMEOUT;
    }
    if (card && !s.card.ready) card->ready = false;
    switch (rc) {
    case SCI2_OK: return KUI_LOADER_SD_OK;
    case SCI2_ARGUMENT: return KUI_LOADER_SD_ARGUMENT;
    case SCI2_RANGE: return KUI_LOADER_SD_RANGE;
    case SCI2_BUSY: return KUI_LOADER_SD_NOT_READY;
    case SCI2_CRC: return KUI_LOADER_SD_CRC;
    case SCI2_TOKEN:
    case SCI2_SHORT: return KUI_LOADER_SD_TOKEN;
    case SCI2_CARD:
    case SCI2_PROTOCOL: return KUI_LOADER_SD_COMMAND;
    case SCI2_IO:
        note("SCI2 transfer");
        return KUI_LOADER_SD_TIMEOUT;
    default: return KUI_LOADER_SD_TIMEOUT;
    }
}

/* The checks every original entry point makes before touching the card. */
static enum kui_loader_sd_result admit(const struct kui_loader_sd *card,
                                       uint32_t lba, uint32_t count) {
    if (!card->ready || !s.card.ready) return KUI_LOADER_SD_NOT_READY;
    if (!s.acquired || s.fault) return KUI_LOADER_SD_TIMEOUT;
    if ((uint64_t)lba + count > card->blocks ||
        (!card->high_capacity && (uint64_t)lba + count > (UINT64_C(1) << 23)))
        return KUI_LOADER_SD_RANGE;
    return KUI_LOADER_SD_OK;
}

#ifdef KUI_SCI2_COMPAT_TEST
/* Host tests model a power cycle between cases. */
void kui_sci2_sd_test_reset(void);
void kui_sci2_sd_test_reset(void) {
    s.port = 0;
    s.io = (struct sci2_io){0};
    s.card = (struct sci2_card){0};
    s.writer = (struct sci2_writer){0};
    s.slots = 0;
    s.slot_bytes = 0;
    s.slot_blocks = 0;
    s.problem = 0;
    s.last = SCI2_OK;
    s.acquired = s.fault = s.quarantined = s.dma = false;
}
#endif

bool kui_sci2_sd_set_port(const struct kui_sci2_sd_port *p) {
    if (s.acquired || s.quarantined || (p && (!p->open || !p->close))) return false;
    s.port = p;
    return true;
}

bool kui_sci2_sd_set_slots(uint8_t *slots, size_t bytes, uint32_t blocks) {
    if (s.acquired || s.quarantined) return false;
    if (slots && (blocks < 2 || blocks > 128 || bytes < SCI2_SLOT_BYTES(blocks) ||
                  (uintptr_t)slots % 32))
        return false;
    s.slots = slots;
    s.slot_bytes = slots ? bytes : 0;
    s.slot_blocks = slots ? blocks : 0;
    s.dma = false;
    return true;
}

enum kui_loader_sd_result kui_sci2_sd_acquire(void) {
    if (s.acquired) return KUI_LOADER_SD_NOT_READY;
    if (s.quarantined) return KUI_LOADER_SD_TIMEOUT;
    const struct kui_sci2_sd_port *p = port();
    if (!p) return KUI_LOADER_SD_UNSUPPORTED;
    struct sci2_io io = {0};
    if (!p->open(p->ctx, &io)) return KUI_LOADER_SD_UNSUPPORTED;
    if (!io.select || !io.fast || !io.exchange) {
        if (!p->close(p->ctx)) s.quarantined = true;
        return KUI_LOADER_SD_UNSUPPORTED;
    }
    s.io = io;
    s.acquired = true;
    s.fault = false;
    s.problem = 0;
    s.last = SCI2_OK;
    /* The port opens at setup speed. A card kept from an earlier lease
     * was left at full speed, so bring the port back up to it. */
    if (s.card.ready) {
        s.card.io = io;
        if (!io.fast(io.ctx, true)) {
            s.card.ready = false;
            note("SCI2 clock setup");
        }
    }
    return KUI_LOADER_SD_OK;
}

void kui_sci2_sd_release(void) {
    if (!s.acquired) return;
    if (s.card.active && !s.card.poisoned && sci2_stop(&s.card) != SCI2_OK)
        note("SCI2 stream stop");
    if (s.card.poisoned) {
        s.quarantined = true;
        note("SCI2 poisoned");
    }
    const struct kui_sci2_sd_port *p = port();
    if (!p->close(p->ctx)) {
        const char *reason = p->fault ? p->fault(p->ctx) : 0;
        s.quarantined = true;
        s.card.ready = false;
        note(reason ? reason : "SCI2 restore");
    }
    s.acquired = false;
}

bool kui_sci2_sd_healthy(void) { return s.acquired && !s.fault; }
bool kui_sci2_sd_faulted(void) { return s.fault; }
const char *kui_sci2_sd_release_problem(void) { return s.fault ? s.problem : 0; }
bool kui_sci2_sd_quarantined(void) { return s.quarantined; }
enum sci2_result kui_sci2_sd_last(void) { return s.last; }

enum kui_loader_sd_result kui_sci2_sd_init(struct kui_loader_sd *card) {
    if (!card) return KUI_LOADER_SD_ARGUMENT;
    *card = (struct kui_loader_sd){ .slow = true, .last_response = 0xff };
    if (!s.acquired || s.fault) return KUI_LOADER_SD_TIMEOUT;
    s.dma = false;
    enum sci2_result rc = sci2_card_init(&s.card, &s.io);
    if (rc != SCI2_OK) {
        enum kui_loader_sd_result out = map(card, rc);
        /* The original reports an unreadable CSD as a capacity problem. */
        return rc == SCI2_PROTOCOL ? KUI_LOADER_SD_CAPACITY :
               rc == SCI2_CARD ? KUI_LOADER_SD_UNSUPPORTED : out;
    }
    s.writer = (struct sci2_writer){0};
    if (s.slots && s.io.start && s.io.finish)
        s.dma = sci2_prepare(&s.reader, s.slots, s.slot_bytes, s.slot_blocks);
    card->blocks = s.card.blocks;
    card->high_capacity = s.card.block_addressed;
    card->slow = false;
    card->ready = true;
    card->last_command = 9;
    card->last_response = 0;
    s.last = SCI2_OK;
    return KUI_LOADER_SD_OK;
}

static enum kui_loader_sd_result finish(struct kui_loader_sd *card, uint8_t command,
                                        enum sci2_result rc) {
    card->last_command = command;
    card->last_response = rc == SCI2_OK ? 0 : 0xff;
    return map(card, rc);
}

enum kui_loader_sd_result kui_sci2_sd_read(
    struct kui_loader_sd *card, uint32_t lba, uint32_t count, void *out) {
    if (!card || !out || !count || count > KUI_LOADER_SD_MAX_READ_BLOCKS)
        return KUI_LOADER_SD_ARGUMENT;
    enum kui_loader_sd_result r = admit(card, lba, count);
    if (r != KUI_LOADER_SD_OK) return r;
    /* One CMD17 per block, as the original read does. */
    uint8_t *dst = out;
    for (uint32_t i = 0; i < count; ++i) {
        r = finish(card, 17, sci2_read_pio(&s.card, lba + i, 1, dst + (size_t)i * 512));
        if (r != KUI_LOADER_SD_OK) return r;
    }
    return KUI_LOADER_SD_OK;
}

enum kui_loader_sd_result kui_sci2_sd_read_multi(
    struct kui_loader_sd *card, uint32_t lba, uint32_t count, void *out) {
    if (!card || !out || !count || count > KUI_LOADER_SD_MAX_READ_BLOCKS)
        return KUI_LOADER_SD_ARGUMENT;
    enum kui_loader_sd_result r = admit(card, lba, count);
    if (r != KUI_LOADER_SD_OK) return r;
    enum sci2_result rc = s.dma ? sci2_read(&s.reader, &s.card, lba, count, out) :
                                  sci2_read_pio(&s.card, lba, count, out);
    return finish(card, count > 1 ? 18 : 17, rc);
}

static bool receive(uint8_t *b) { return s.io.exchange(s.io.ctx, 0xff, b); }

static uint16_t fold(uint16_t crc, uint8_t byte) {
    unsigned x = (crc >> 8) ^ byte;
    x ^= x >> 4;
    return (uint16_t)((crc << 8) ^ (x << 12) ^ (x << 5) ^ x);
}

/* End a stream on every path. sci2_stop sends CMD12 and deselects. */
static enum kui_loader_sd_result end_stream(struct kui_loader_sd *card,
    struct kui_loader_sd_stream *stream, enum sci2_result rc) {
    stream->active = false;
    stream->remaining = 0;
    if (rc == SCI2_IO) {
        /* The byte position is unknown. Lift chip select and stop there. */
        (void)s.io.select(s.io.ctx, false);
        s.card.active = false;
        s.card.ready = false;
        return finish(card, 18, rc);
    }
    enum sci2_result stopped = s.card.active ? sci2_stop(&s.card) : SCI2_OK;
    if (stopped != SCI2_OK) {
        s.card.ready = false;
        return finish(card, 12, stopped);
    }
    if (rc == SCI2_TIMEOUT || rc == SCI2_TOKEN) s.card.ready = false;
    return finish(card, 18, rc);
}

enum kui_loader_sd_result kui_sci2_sd_stream_start(
    struct kui_loader_sd *card, struct kui_loader_sd_stream *stream,
    uint32_t lba, uint32_t count) {
    if (!card || !stream || !count || count > KUI_LOADER_SD_MAX_READ_BLOCKS || stream->active)
        return KUI_LOADER_SD_ARGUMENT;
    enum kui_loader_sd_result r = admit(card, lba, count);
    if (r != KUI_LOADER_SD_OK) return r;
    /* sci2_begin stops and deselects by itself when it fails. */
    r = finish(card, 18, sci2_begin(&s.card, lba, count));
    if (r != KUI_LOADER_SD_OK) return r;
    *stream = (struct kui_loader_sd_stream){
        .remaining = count, .next_lba = lba, .active = true
    };
    return KUI_LOADER_SD_OK;
}

enum kui_loader_sd_result kui_sci2_sd_stream_next(
    struct kui_loader_sd *card, struct kui_loader_sd_stream *stream, void *out) {
    if (!card || !stream || !out || !stream->active || !stream->remaining)
        return KUI_LOADER_SD_ARGUMENT;
    if (!s.acquired || !s.card.active) {
        stream->active = false;
        return KUI_LOADER_SD_NOT_READY;
    }
    /* The data token is already consumed, by begin or by the last call. */
    uint8_t *dst = out, hi = 0, lo = 0;
    uint16_t crc = 0;
    enum sci2_result rc = SCI2_OK;
    for (unsigned i = 0; i < 512 && rc == SCI2_OK; ++i) {
        if (!receive(&dst[i])) rc = SCI2_IO;
        else crc = fold(crc, dst[i]);
    }
    if (rc == SCI2_OK && (!receive(&hi) || !receive(&lo))) rc = SCI2_IO;
    if (rc == SCI2_OK && crc != (uint16_t)((hi << 8) | lo)) rc = SCI2_CRC;
    if (rc != SCI2_OK) return end_stream(card, stream, rc);
    ++stream->next_lba;
    if (!--stream->remaining) return end_stream(card, stream, SCI2_OK);
    rc = SCI2_TIMEOUT;
    for (uint32_t i = 0; i < TOKEN_BYTES; ++i) {
        uint8_t b;
        if (!receive(&b)) { rc = SCI2_IO; break; }
        if (b != 0xff) { rc = b == 0xfe ? SCI2_OK : SCI2_TOKEN; break; }
    }
    if (rc != SCI2_OK) return end_stream(card, stream, rc);
    card->last_command = 18;
    card->last_response = 0;
    return KUI_LOADER_SD_OK;
}

enum kui_loader_sd_result kui_sci2_sd_stream_stop(
    struct kui_loader_sd *card, struct kui_loader_sd_stream *stream) {
    if (!card || !stream) return KUI_LOADER_SD_ARGUMENT;
    if (!stream->active) return KUI_LOADER_SD_OK;
    return end_stream(card, stream, SCI2_OK);
}

void kui_sci2_sd_shutdown(struct kui_loader_sd *card) {
    if (!card || !card->ready) return;
    card->ready = false;
    s.card.ready = false;
    kui_sci2_sd_release();
}

enum kui_loader_sd_result kui_sci2_sd_write(
    struct kui_loader_sd *card, uint32_t lba, uint32_t count, const uint8_t *data) {
    if (!card || !data || !count) return KUI_LOADER_SD_ARGUMENT;
    enum kui_loader_sd_result r = admit(card, lba, count);
    if (r != KUI_LOADER_SD_OK) return r;
    /* Programmed transfers. A failed write is never replayed. */
    r = finish(card, count > 1 ? 25 : 24, sci2_write(&s.writer, &s.card, lba, count, data));
    if (r != KUI_LOADER_SD_OK) card->ready = false;
    return r;
}

enum kui_loader_sd_result kui_sci2_sd_sync(struct kui_loader_sd *card) {
    if (!card) return KUI_LOADER_SD_ARGUMENT;
    enum kui_loader_sd_result r = admit(card, 0, 0);
    if (r != KUI_LOADER_SD_OK) return r;
    r = finish(card, 13, sci2_sync(&s.card));
    if (r != KUI_LOADER_SD_OK) card->ready = false;
    return r;
}
