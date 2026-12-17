/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by TacitusVox
 * Script a card's exact SPI transaction independently of the writer. DMA
 * consumes either the payload or a complete reversed token/data/CRC frame.
 */
#include "writer.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { MAX_BLOCKS = 257, SCRIPT_BYTES = MAX_BLOCKS * 560, NORMAL_POLLS = 1u << 20 };
enum mode {
    PIO, SERIAL, PIPELINE, FRAME, FRAME_PIPELINE, FRAME_PREPARE,
    FRAME_REPLY, FRAME_POLL, FRAME_BOTH
};
enum hint { NO_HINT, HINT, ILLEGAL_CMD55, ILLEGAL_ACMD23 };
enum fault {
    OK, NO_SELECT, NO_RELEASE, NO_TRAILING, NO_COMMAND_REPLY, COMMAND_CRC,
    COMMAND_REJECT, NO_START, NO_FINISH, LOST_CARD, NO_DATA_REPLY,
    BAD_RESPONSE, DATA_CRC, WRITE_ERROR, STUCK_BUSY, STUCK_STOP, BAD_STOP,
    STATUS_R1, STATUS_R2, HINT_IO, NO_PREPARE, POLL_IO, POLL_OVERRUN
};

struct peer {
    enum fault fault;
    unsigned size, pos, busy, polls, count, trailing, tick_reads;
    unsigned starts, finishes, prepares, replies, waits;
    unsigned first_busy;
    unsigned payload[MAX_BLOCKS];
    bool selected;
    const uint8_t *active;
    uint8_t previous[544];
};
static uint8_t tx[SCRIPT_BYTES], rx[SCRIPT_BYTES];
static uint8_t source[MAX_BLOCKS * 512 + 4], original[sizeof source];
static struct sci2_card card;
static struct sci2_writer writer;
static struct peer p;

static void byte(uint8_t out, uint8_t in) {
    assert(p.size < SCRIPT_BYTES);
    tx[p.size] = out;
    rx[p.size++] = in;
}

static void ready(unsigned n) {
    p.busy += n;
    for (unsigned i = 0; i < n; ++i) byte(0xff, 0);
    byte(0xff, 0xff);
}

static void command(unsigned cmd, uint32_t arg, uint8_t response) {
    /* CRC7 via polynomial division, independent of the driver's shift loop. */
    uint64_t frame = ((uint64_t)(0x40 | cmd) << 32) | arg;
    uint64_t rem = frame << 7;
    for (int i = 39; i >= 0; --i)
        if (rem & (UINT64_C(0x80) << i)) rem ^= UINT64_C(0x89) << i;
    if (cmd != 12) byte(0xff, 0xff);
    for (int i = 4; i >= 0; --i) byte(frame >> (i * 8), 0xff);
    byte((rem << 1) | 1, 0xff);
    if (cmd == 12) byte(0xff, 4); /* Ignore a stuff byte resembling R1. */
    byte(0xff, 0xff);
    byte(0xff, response);
}

static void status(void) {
    command(13, 0, p.fault == STATUS_R1 ? 4 : 0);
    byte(0xff, p.fault == STATUS_R2 ? 0x20 : 0);
}

static void payload(const uint8_t *data) {
    uint16_t crc = 0;
    for (unsigned i = 0; i < 512; ++i) {
        byte(data[i], 0xff);
        crc ^= data[i] << 8;
        for (unsigned j = 0; j < 8; ++j)
            crc = (crc << 1) ^ ((crc & 0x8000) ? 0x1021 : 0);
    }
    byte(crc >> 8, 0xff);
    byte(crc, 0xff);
}

static void script(uint32_t lba, unsigned count, const uint8_t *data,
                   enum fault fault, enum hint hint) {
    p = (struct peer){.count = count, .fault = fault};
    ready(2);
    if (count > 1 && hint != NO_HINT) {
        command(55, 0, hint == ILLEGAL_CMD55 ? 4 : 0);
        if (hint != ILLEGAL_CMD55)
            command(23, count, hint == ILLEGAL_ACMD23 ? 4 : 0);
    }
    uint8_t r1 = fault == COMMAND_REJECT ? 4 : fault == COMMAND_CRC ? 8 :
                 fault == NO_COMMAND_REPLY ? 0xff : 0;
    command(count > 1 ? 25 : 24, card.block_addressed ? lba : lba * 512, r1);
    if (r1) return;
    ready(0);
    for (unsigned i = 0; i < count; ++i) {
        /* Fail the second block to expose accidental retries or continuation. */
        enum fault here = i == (count > 1 ? 1u : 0u) ? fault : OK;
        byte(count > 1 ? 0xfc : 0xfe, 0xff);
        p.payload[i] = p.size;
        payload(data + i * 512);
        if (here == NO_DATA_REPLY) return;
        /* Include both an immediate response and one on the 16th byte. */
        for (unsigned j = 0; j < i % 16; ++j) byte(0xff, 0xff);
        byte(0xff, here == DATA_CRC || here == BAD_STOP ? 0xeb :
                   here == WRITE_ERROR ? 0xed : here == BAD_RESPONSE ? 0x09 : 0xe5);
        if (here == STUCK_BUSY || here == BAD_RESPONSE) return;
        ready(i % 7);
        if (here == DATA_CRC || here == WRITE_ERROR || here == BAD_STOP) {
            if (count > 1) {
                command(12, 0, here == BAD_STOP ? 4 : 0);
                if (here != BAD_STOP) ready(3);
            }
            return;
        }
    }
    if (count > 1) {
        byte(0xfd, 0xff);
        byte(0xff, 0xff); /* The card doesn't assert busy until the next byte. */
        if (fault == STUCK_STOP) return;
        ready(5);
    }
    status();
}

static bool select_card(void *ctx, bool selected) {
    assert(ctx == &p && selected != p.selected);
    if (selected && p.fault == NO_SELECT) return false;
    p.selected = selected;
    return selected || p.fault != NO_RELEASE;
}

static bool exchange(void *ctx, uint8_t out, uint8_t *in) {
    assert(ctx == &p && !p.active);
    if (!p.selected) {
        assert(out == 0xff);
        ++p.trailing;
        *in = 0xff;
        return p.fault != NO_TRAILING;
    }
    if (p.pos == p.size) {
        ++p.polls;
        assert(out == 0xff && p.polls < 10000000);
        assert(p.fault == STUCK_BUSY || p.fault == STUCK_STOP ||
               p.fault == NO_DATA_REPLY || p.fault == NO_COMMAND_REPLY);
        *in = p.fault == STUCK_BUSY || p.fault == STUCK_STOP ? 0 : 0xff;
        return true;
    }
    assert(out == tx[p.pos]);
    if (p.fault == HINT_IO && p.pos + 1 == p.size) return false;
    if (p.fault == LOST_CARD && p.pos == p.payload[1] + (writer.frame ? 514 : 513))
        return false;
    *in = rx[p.pos++];
    return true;
}

/* Each byte takes one tick. The first ready wait crosses the clock wrap. */
static uint32_t ticks(void) {
    ++p.tick_reads;
    return UINT32_MAX - 1 + p.pos + p.polls;
}

static unsigned dma_offset(unsigned block) {
    assert(block < p.count && p.payload[block]);
    return p.payload[block] - (writer.frame != NULL);
}

static void check_wire(const uint8_t *wire, unsigned block) {
    unsigned offset = dma_offset(block);
    for (unsigned i = 0; i < (writer.frame ? 515u : 512u); ++i) {
        unsigned b = tx[offset + i], reversed = 0;
        for (unsigned j = 0; j < 8; ++j) reversed = reversed * 2 + ((b >> j) & 1);
        assert(wire[i] == reversed);
    }
}

static bool start(void *ctx, const uint8_t *wire) {
    assert(ctx == &p && p.selected && !p.active && !((uintptr_t)wire & 31));
    if (writer.prepare) assert(p.prepares == p.starts);
    assert(p.pos == dma_offset(p.starts));
    check_wire(wire, p.starts);
    if (p.starts++ == 1 && p.fault == NO_START) return false;
    p.active = wire;
    assert(wire == writer.wire[p.finishes % 2]);
    memcpy(p.previous, writer.wire[wire == writer.wire[0]], sizeof p.previous);
    return true;
}

static bool prepare(void *ctx, const uint8_t *wire) {
    assert(ctx == &p && p.selected && p.active && wire != p.active);
    assert(p.starts < p.count && p.prepares + 1 == p.starts);
    assert(wire == writer.wire[p.starts % 2]);
    if (p.payload[p.starts]) check_wire(wire, p.starts);
    ++p.prepares;
    return p.prepares != 2 || p.fault != NO_PREPARE;
}

static enum sci2_result finish(void *ctx) {
    assert(ctx == &p && p.selected && p.active);
    check_wire(p.active, p.finishes);
    unsigned other = p.active == writer.wire[0];
    if (writer.pipeline && p.starts < p.count && p.payload[p.starts])
        check_wire(writer.wire[other], p.starts);
    else if (!writer.pipeline || p.starts == p.count)
        assert(!memcmp(writer.wire[other], p.previous, sizeof p.previous));
    if (p.finishes++ == 1 && p.fault == NO_FINISH) return SCI2_SHORT;
    p.pos += writer.frame ? 515 : 512;
    p.active = NULL;
    return SCI2_OK;
}

static enum sci2_result finish_reply(void *ctx, uint8_t *first) {
    ++p.replies;
    enum sci2_result rc = finish(ctx);
    if (rc != SCI2_OK) return rc;
    return exchange(ctx, 0xff, first) ? SCI2_OK : SCI2_IO;
}

static enum sci2_result poll(void *ctx, uint32_t limit, uint32_t *busy) {
    assert(ctx == &p && p.selected && !p.active);
    ++p.waits;
    assert(p.waits == p.finishes);
    /* No command, stop or unrecognized response may use this callback. */
    unsigned reply = rx[p.pos - 1] & 0x1fu;
    assert(reply == 5 || reply == 0x0b || reply == 0x0d);
    assert(limit == (writer.preview_wait && reply == 5 ? 2u : 1u) * NORMAL_POLLS);
    if (p.waits == 2 && p.fault == POLL_OVERRUN) {
        *busy = limit;
        return SCI2_OK;
    }
    /* Simulate a long run of zero bytes before the first scripted ready byte. */
    *busy = p.waits == 1 ? p.first_busy : 0;
    if (p.waits == 2 && p.fault == POLL_IO) return SCI2_IO;
    while (*busy < limit) {
        uint8_t value;
        if (!exchange(ctx, 0xff, &value)) return SCI2_IO;
        if (value == 0xff) return SCI2_OK;
        ++*busy;
    }
    return SCI2_TIMEOUT;
}

static void setup(enum mode mode, bool hc) {
    p = (struct peer){0};
    card = (struct sci2_card){
        .ready = true, .block_addressed = hc, .blocks = UINT64_C(1) << (hc ? 32 : 23),
        .io = {.ctx = &p, .select = select_card, .exchange = exchange}
    };
    writer = (struct sci2_writer){.pipeline = mode == PIPELINE || mode >= FRAME_PIPELINE};
    _Static_assert(sizeof writer.wire[0] == sizeof p.previous, "DMA slot stride");
    if (mode != PIO) {
        if (mode >= FRAME) writer.frame = start;
        else writer.start = start;
        if (mode >= FRAME_PREPARE) writer.prepare = prepare;
        if (mode == FRAME_REPLY || mode == FRAME_BOTH) writer.finish_reply = finish_reply;
        if (mode == FRAME_POLL || mode == FRAME_BOTH) writer.poll = poll;
        writer.finish = finish;
    }
}

static void success(enum mode mode, bool hc, bool hinted) {
    setup(mode, hc);
    writer.preerase = hinted;
    if (hinted) writer.ticks = ticks;
    writer.slow_threshold = 7;
    uint32_t slow = 0;
    /* Include a count whose ACMD23 argument needs more than one byte. */
    const unsigned sizes[] = {1, 2, 3, 128, 147, MAX_BLOCKS};
    unsigned blocks = 0, busy = 0, calls = 0;
    /* Force a carry in the cumulative counter as the raw timer wraps. */
    uint64_t elapsed = writer.ticks ? UINT32_MAX - 1u : 0;
    writer.ready_ticks = elapsed;
    for (unsigned i = 0; i < sizeof sizes / sizeof sizes[0]; ++i) {
        unsigned n = sizes[i];
        uint32_t lba = (uint32_t)(card.blocks - n);
        const uint8_t *src = source + i % 4; /* includes misaligned inputs */
        script(lba, n, src, OK, hinted ? HINT : NO_HINT);
        assert(sci2_write(&writer, &card, lba, n, src) == SCI2_OK);
        assert(p.pos == p.size && !p.active && !p.selected && p.trailing == 1);
        assert(p.starts == (mode == PIO ? 0 : n) && p.finishes == p.starts);
        assert(p.prepares == (writer.prepare ? n - 1 : 0));
        assert(p.replies == (writer.finish_reply ? n : 0));
        assert(p.waits == (writer.poll ? n : 0));
        blocks += n;
        busy += p.busy;
        assert(writer.singles == 1 && writer.multis == i);
        assert(writer.blocks == blocks && writer.busy_bytes == busy);
        assert(writer.reply_calls == (writer.finish_reply ? blocks : 0));
        assert(writer.poll_calls == (writer.poll ? blocks : 0));
        assert(writer.hints == (hinted ? i : 0) && !writer.unsupported);
        if (writer.ticks) {
            /* Selection, post-command, each block, then (for CMD25) stop.
             * Stop also consumes one byte before busy can be observed. */
            unsigned waits = 2 + n + (n > 1);
            assert(p.tick_reads == waits * 2);
            calls += waits;
            elapsed += p.busy + waits + (n > 1);
        }
        /* The seven-tick stop and each seventh data wait hit the cutoff. */
        if (writer.ticks) slow += (n > 1) + n / 7;
        assert(writer.slow_calls == slow && writer.slow_ticks == 7u * slow);
        assert(writer.ready_calls == calls && writer.ready_ticks == elapsed);
        assert(writer.max_ready_ticks == (writer.ticks ? (n > 1 ? 7u : 3u) : 0u));
        assert(!memcmp(original, source, sizeof source));

        p = (struct peer){0};
        ready(3);
        status();
        assert(sci2_sync(&card) == SCI2_OK);
        assert(p.pos == p.size && !p.selected && p.trailing == 1);
        assert(!p.tick_reads);
        assert(card.ready && !card.active && !card.poisoned);
    }
}

static void fallback(enum hint illegal) {
    setup(FRAME_PIPELINE, true);
    writer.preerase = true;
    /* The first illegal command disables hints for this card lease. */
    for (unsigned i = 0; i < 2; ++i) {
        script(17, 3, source, OK, i ? NO_HINT : illegal);
        assert(sci2_write(&writer, &card, 17, 3, source) == SCI2_OK);
        assert(p.pos == p.size && !p.selected && p.trailing == 1);
        assert(!writer.hints && writer.unsupported == 1);
        assert(writer.multis == i + 1 && writer.blocks == (i + 1) * 3);
    }
}

static void hint_error(unsigned cmd, uint8_t r1, enum fault fault,
                       enum sci2_result want) {
    setup(FRAME_PIPELINE, true);
    writer.preerase = true;
    p.fault = fault;
    ready(2);
    if (cmd == 23) command(55, 0, 0);
    command(cmd, cmd == 23 ? 3 : 0, r1);
    assert(sci2_write(&writer, &card, 17, 3, source) == want);
    assert(!writer.hints && !writer.unsupported && !writer.multis && !writer.blocks);
    assert(p.pos + (fault == HINT_IO) == p.size && !p.selected && !p.starts);
    assert(!card.ready && !card.active && card.poisoned == (want == SCI2_POISONED));
    assert(p.trailing == (want != SCI2_POISONED));
}

static void check_rejection(enum mode mode, unsigned count, enum fault fault, enum sci2_result want,
                            bool preview) {
    setup(mode, true);
    writer.preview_wait = preview;
    writer.ticks = ticks;
    writer.preerase = mode >= FRAME_PIPELINE;
    script(17, count, source + 1, fault, writer.preerase ? HINT : NO_HINT);
    assert(sci2_write(&writer, &card, 17, count, source + 1) == want);
    assert(!writer.late_ready);
    assert(!card.ready && !card.active && card.poisoned == (want == SCI2_POISONED));
    assert(!memcmp(original, source, sizeof source));
    if (fault == NO_START || fault == NO_FINISH || fault == LOST_CARD ||
        fault == NO_DATA_REPLY || fault == STUCK_BUSY || fault == BAD_RESPONSE ||
        fault == DATA_CRC || fault == WRITE_ERROR || fault == BAD_STOP)
        assert(writer.blocks == (count > 1 ? 1u : 0u));
    if (want != SCI2_POISONED)
        assert(p.pos == p.size && !p.selected && !p.active && p.trailing == 1);
    if (fault == NO_START || fault == NO_FINISH || fault == NO_PREPARE)
        assert(p.starts == 2 && !p.trailing && p.selected);
    if (fault == NO_PREPARE) {
        /* Drain the active DMA but don't clock even its data response. */
        assert(p.prepares == 2 && p.finishes == 2 && !p.active);
        assert(p.pos == p.payload[1] + 514 && writer.blocks == 1);
        assert(p.replies == (unsigned)(writer.finish_reply != NULL));
    }
    assert(p.replies == writer.reply_calls && p.waits == writer.poll_calls);
    if (fault == NO_DATA_REPLY) assert(p.polls == 16);
    if (fault == POLL_IO || fault == POLL_OVERRUN)
        assert(writer.blocks == 1 && p.waits == 2 && !p.active && !p.trailing);
    if (writer.poll && (fault == DATA_CRC || fault == WRITE_ERROR || fault == BAD_STOP))
        assert(p.waits == (count > 1 ? 2u : 1u));
    if (fault == STUCK_BUSY || fault == STUCK_STOP) {
        assert(p.polls + (fault == STUCK_STOP) ==
               (preview && fault == STUCK_BUSY ? 2u : 1u) * NORMAL_POLLS);
        /* Count the timed-out wait, including the stop token's delay byte. */
        assert(writer.ready_calls == (fault == STUCK_BUSY ? 4u : 6u));
        assert(writer.ready_ticks == (fault == STUCK_BUSY ? 5u : 11u) + p.polls);
        assert(writer.max_ready_ticks == p.polls + (fault == STUCK_STOP));
        assert(!writer.slow_calls && !writer.slow_ticks);
    }
    unsigned pos = p.pos, starts = p.starts, polls = p.polls, trailing = p.trailing;
    enum sci2_result latched = card.poisoned ? SCI2_POISONED : SCI2_CARD;
    assert(sci2_write(&writer, &card, 17, count, source + 1) == latched);
    assert(sci2_sync(&card) == latched);
    assert(p.pos == pos && p.starts == starts && p.polls == polls && p.trailing == trailing);
}

static void reject(enum mode mode, unsigned count, enum fault fault, enum sci2_result want) {
    check_rejection(mode, count, fault, want, false);
}

static void preview_waits(void) {
    const unsigned busy[] = { NORMAL_POLLS - 1, NORMAL_POLLS, 2 * NORMAL_POLLS - 1 };
    for (unsigned i = 0; i < sizeof busy / sizeof busy[0]; ++i) {
        setup(FRAME_POLL, true);
        writer.preview_wait = true;
        script(17, 3, source, OK, NO_HINT);
        p.first_busy = busy[i];
        assert(sci2_write(&writer, &card, 17, 3, source) == SCI2_OK);
        assert(p.starts == 3 && p.waits == 3 && p.pos == p.size);
        assert(writer.blocks == 3 && writer.busy_bytes == p.busy + busy[i]);
        assert(writer.late_ready == (i != 0));
    }
    /* Even a successful extended wait still needs a clean CMD13. */
    setup(FRAME_POLL, true);
    writer.preview_wait = true;
    script(17, 1, source, STATUS_R2, NO_HINT);
    p.first_busy = NORMAL_POLLS;
    assert(sci2_write(&writer, &card, 17, 1, source) == SCI2_CARD);
    assert(writer.late_ready && p.starts == 1 && p.pos == p.size && !card.ready);
    check_rejection(FRAME_POLL, 3, DATA_CRC, SCI2_CRC, true);
    check_rejection(FRAME_POLL, 3, WRITE_ERROR, SCI2_TOKEN, true);
    check_rejection(FRAME_POLL, 3, POLL_OVERRUN, SCI2_POISONED, true);
    check_rejection(FRAME_POLL, 3, STUCK_BUSY, SCI2_POISONED, true);
    check_rejection(FRAME_POLL, 3, STUCK_STOP, SCI2_POISONED, true);
}

static void bounds(void) {
    assert(sci2_sync(&card) == SCI2_CARD);
    assert(sci2_write(&writer, &card, 0, 1, source) == SCI2_CARD);
    setup(PIPELINE, true);
    assert(sci2_sync(NULL) == SCI2_ARGUMENT);
    assert(sci2_write(NULL, &card, 0, 1, source) == SCI2_ARGUMENT);
    assert(sci2_write(&writer, NULL, 0, 1, source) == SCI2_ARGUMENT);
    assert(sci2_write(&writer, &card, 0, 0, source) == SCI2_ARGUMENT);
    assert(sci2_write(&writer, &card, 0, 1, NULL) == SCI2_ARGUMENT);
    assert(sci2_write(&writer, &card, 0, 1, writer.wire[1]) == SCI2_ARGUMENT);
    assert(sci2_write(&writer, &card, 0, 1, &card) == SCI2_ARGUMENT);
    assert(sci2_write(&writer, &card, UINT32_MAX, 2, source) == SCI2_RANGE);
    assert(sci2_write(&writer, &card, 0, UINT32_MAX / 512u + 1, source) == SCI2_RANGE);
    const void *wrap = (const void *)(UINTPTR_MAX - 510);
    assert(sci2_write(&writer, &card, 0, 1, wrap) == SCI2_RANGE);
    card.block_addressed = false;
    assert(sci2_write(&writer, &card, (1u << 23) - 1, 2, source) == SCI2_RANGE);
    card.blocks = 16;
    assert(sci2_write(&writer, &card, 15, 2, source) == SCI2_RANGE);
    card.active = true;
    assert(sci2_write(&writer, &card, 0, 1, source) == SCI2_BUSY);
    assert(sci2_sync(&card) == SCI2_BUSY);
    card.active = false;
    writer.finish_reply = finish_reply;
    assert(sci2_write(&writer, &card, 0, 1, source) == SCI2_ARGUMENT);
    writer.finish_reply = NULL;
    writer.poll = poll;
    assert(sci2_write(&writer, &card, 0, 1, source) == SCI2_ARGUMENT);
    writer.poll = NULL;
    writer.prepare = prepare;
    assert(sci2_write(&writer, &card, 0, 1, source) == SCI2_ARGUMENT);
    writer.prepare = NULL;
    writer.start = NULL;
    assert(sci2_write(&writer, &card, 0, 1, source) == SCI2_ARGUMENT);
    writer.start = start;
    writer.frame = start;
    assert(sci2_write(&writer, &card, 0, 1, source) == SCI2_ARGUMENT);
    writer.frame = NULL;
    writer.finish = NULL;
    assert(sci2_write(&writer, &card, 0, 1, source) == SCI2_ARGUMENT);
    writer.start = NULL;
    writer.frame = start;
    assert(sci2_write(&writer, &card, 0, 1, source) == SCI2_ARGUMENT);
    writer.finish_reply = finish_reply;
    assert(sci2_write(&writer, &card, 0, 1, source) == SCI2_ARGUMENT);
    writer.finish = finish;
    writer.pipeline = false;
    writer.prepare = prepare;
    assert(sci2_write(&writer, &card, 0, 1, source) == SCI2_ARGUMENT);
    assert(!p.selected && !p.trailing && !writer.multis && !writer.singles && card.ready);
}

int main(void) {
    uint32_t seed = 0x843fe142;
    for (unsigned i = 0; i < sizeof source; ++i) {
        seed ^= seed << 13;
        seed ^= seed >> 17;
        seed ^= seed << 5;
        original[i] = source[i] = i < 512 ? (uint8_t)i : (uint8_t)seed;
    }
    bounds();
    preview_waits();
    fallback(ILLEGAL_CMD55);
    fallback(ILLEGAL_ACMD23);
    const unsigned commands[] = {55, 23};
    for (unsigned i = 0; i < sizeof commands / sizeof commands[0]; ++i) {
        hint_error(commands[i], 0x0c, OK, SCI2_CRC);
        hint_error(commands[i], 0x05, OK, SCI2_CARD);
        hint_error(commands[i], 0x40, OK, SCI2_CARD);
        hint_error(commands[i], 0xff, NO_COMMAND_REPLY, SCI2_POISONED);
        hint_error(commands[i], 0x00, HINT_IO, SCI2_POISONED);
    }
    for (enum mode mode = PIO; mode <= FRAME_BOTH; ++mode) {
        success(mode, false, false);
        success(mode, true, false);
        success(mode, false, true);
        success(mode, true, true);
        reject(mode, 1, DATA_CRC, SCI2_CRC);
        reject(mode, 3, DATA_CRC, SCI2_CRC);
        reject(mode, 3, WRITE_ERROR, SCI2_TOKEN);
        reject(mode, 3, COMMAND_CRC, SCI2_CRC);
        reject(mode, 3, COMMAND_REJECT, SCI2_CARD);
        reject(mode, 3, STATUS_R1, SCI2_CARD);
        reject(mode, 3, STATUS_R2, SCI2_CARD);
        reject(mode, 3, LOST_CARD, SCI2_POISONED);
        if (mode != PIO) {
            reject(mode, 3, NO_START, SCI2_POISONED);
            reject(mode, 3, NO_FINISH, SCI2_POISONED);
        }
        if (mode >= FRAME_PREPARE) reject(mode, 3, NO_PREPARE, SCI2_POISONED);
        if (mode == FRAME_POLL || mode == FRAME_BOTH) {
            reject(mode, 3, POLL_IO, SCI2_POISONED);
            reject(mode, 3, POLL_OVERRUN, SCI2_POISONED);
        }
    }
    const enum fault fatal[] = {NO_SELECT, NO_RELEASE, NO_TRAILING, NO_COMMAND_REPLY,
        NO_DATA_REPLY, BAD_RESPONSE, STUCK_BUSY, STUCK_STOP, BAD_STOP};
    for (unsigned i = 0; i < sizeof fatal / sizeof fatal[0]; ++i) {
        reject(PIPELINE, 3, fatal[i], SCI2_POISONED);
        reject(FRAME_PIPELINE, 3, fatal[i], SCI2_POISONED);
        reject(FRAME_BOTH, 3, fatal[i], SCI2_POISONED);
    }
    setup(PIPELINE, true);
    p.fault = STATUS_R2;
    ready(0);
    status();
    assert(sci2_sync(&card) == SCI2_CARD);
    assert(!card.ready && p.pos == p.size && !p.selected);
    setup(PIPELINE, true);
    p.fault = STUCK_BUSY;
    assert(sci2_sync(&card) == SCI2_POISONED);
    assert(!card.ready && card.poisoned && !p.selected && p.polls);
    puts("SCI2 SD writes, sync, DMA overlap, frame replies, polling, pre-erase, timing and faults passed");
}
