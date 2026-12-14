/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by Michael Goers (TacitusVox)
 * Script a card's exact SPI transaction independently of the writer. DMA
 * consumes only the scripted payload, with bit order reversed on the wire.
 */
#include "writer.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { MAX_BLOCKS = 147, SCRIPT_BYTES = MAX_BLOCKS * 560 };
enum mode { PIO, SERIAL, PIPELINE };
enum fault {
    OK, NO_SELECT, NO_RELEASE, NO_TRAILING, NO_COMMAND_REPLY, COMMAND_CRC,
    COMMAND_REJECT, NO_START, NO_FINISH, LOST_CARD, NO_DATA_REPLY,
    BAD_RESPONSE, DATA_CRC, WRITE_ERROR, STUCK_BUSY, STUCK_STOP, BAD_STOP,
    STATUS_R1, STATUS_R2
};

struct peer {
    enum fault fault;
    unsigned size, pos, busy, polls, count, trailing, starts, finishes;
    unsigned payload[MAX_BLOCKS];
    bool selected;
    const uint8_t *active;
    uint8_t previous[512];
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

static void script(uint32_t lba, unsigned count, const uint8_t *data, enum fault fault) {
    p = (struct peer){.count = count, .fault = fault};
    ready(2);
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
        for (unsigned j = 0; j < i % 4; ++j) byte(0xff, 0xff);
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
    if (p.fault == LOST_CARD && p.pos == p.payload[1] + 513) return false;
    *in = rx[p.pos++];
    return true;
}

static void check_wire(const uint8_t *wire, unsigned block) {
    assert(block < p.count && p.payload[block]);
    for (unsigned i = 0; i < 512; ++i) {
        unsigned b = tx[p.payload[block] + i], reversed = 0;
        for (unsigned j = 0; j < 8; ++j) reversed = reversed * 2 + ((b >> j) & 1);
        assert(wire[i] == reversed);
    }
}

static bool start(void *ctx, const uint8_t *wire) {
    assert(ctx == &p && p.selected && !p.active && !((uintptr_t)wire & 31));
    assert(p.starts < p.count && p.pos == p.payload[p.starts]);
    check_wire(wire, p.starts);
    if (p.starts++ == 1 && p.fault == NO_START) return false;
    p.active = wire;
    assert(wire == writer.wire[p.finishes % 2]);
    memcpy(p.previous, writer.wire[wire == writer.wire[0]], 512);
    return true;
}

static enum sci2_result finish(void *ctx) {
    assert(ctx == &p && p.selected && p.active);
    check_wire(p.active, p.finishes);
    unsigned other = p.active == writer.wire[0];
    if (writer.pipeline && p.starts < p.count && p.payload[p.starts])
        check_wire(writer.wire[other], p.starts);
    else if (!writer.pipeline)
        assert(!memcmp(writer.wire[other], p.previous, 512));
    if (p.finishes++ == 1 && p.fault == NO_FINISH) return SCI2_SHORT;
    p.pos += 512;
    p.active = NULL;
    return SCI2_OK;
}

static void setup(enum mode mode, bool hc) {
    p = (struct peer){0};
    card = (struct sci2_card){
        .ready = true, .block_addressed = hc, .blocks = UINT64_C(1) << (hc ? 32 : 23),
        .io = {.ctx = &p, .select = select_card, .exchange = exchange}
    };
    writer = (struct sci2_writer){.pipeline = mode == PIPELINE};
    if (mode != PIO) {
        writer.start = start;
        writer.finish = finish;
    }
}

static void success(enum mode mode, bool hc) {
    setup(mode, hc);
    const unsigned sizes[] = {1, 2, 3, 128, MAX_BLOCKS};
    unsigned blocks = 0, busy = 0;
    for (unsigned i = 0; i < sizeof sizes / sizeof sizes[0]; ++i) {
        unsigned n = sizes[i];
        uint32_t lba = (uint32_t)(card.blocks - n);
        const uint8_t *src = source + i % 4; /* includes misaligned inputs */
        script(lba, n, src, OK);
        assert(sci2_write(&writer, &card, lba, n, src) == SCI2_OK);
        assert(p.pos == p.size && !p.active && !p.selected && p.trailing == 1);
        assert(p.starts == (mode == PIO ? 0 : n) && p.finishes == p.starts);
        blocks += n;
        busy += p.busy;
        assert(writer.singles == 1 && writer.multis == i);
        assert(writer.blocks == blocks && writer.busy_bytes == busy);
        assert(!memcmp(original, source, sizeof source));

        p = (struct peer){0};
        ready(3);
        status();
        assert(sci2_sync(&card) == SCI2_OK);
        assert(p.pos == p.size && !p.selected && p.trailing == 1);
        assert(card.ready && !card.active && !card.poisoned);
    }
}

static void reject(enum mode mode, unsigned count, enum fault fault, enum sci2_result want) {
    setup(mode, true);
    script(17, count, source + 1, fault);
    assert(sci2_write(&writer, &card, 17, count, source + 1) == want);
    assert(!card.ready && !card.active && card.poisoned == (want == SCI2_POISONED));
    assert(!memcmp(original, source, sizeof source));
    if (fault == NO_START || fault == NO_FINISH || fault == LOST_CARD ||
        fault == NO_DATA_REPLY || fault == STUCK_BUSY || fault == BAD_RESPONSE ||
        fault == DATA_CRC || fault == WRITE_ERROR || fault == BAD_STOP)
        assert(writer.blocks == (count > 1 ? 1u : 0u));
    if (want != SCI2_POISONED)
        assert(p.pos == p.size && !p.selected && !p.active && p.trailing == 1);
    if (fault == NO_START || fault == NO_FINISH)
        assert(p.starts == 2 && !p.trailing && p.selected);
    unsigned pos = p.pos, starts = p.starts, polls = p.polls, trailing = p.trailing;
    enum sci2_result latched = card.poisoned ? SCI2_POISONED : SCI2_CARD;
    assert(sci2_write(&writer, &card, 17, count, source + 1) == latched);
    assert(sci2_sync(&card) == latched);
    assert(p.pos == pos && p.starts == starts && p.polls == polls && p.trailing == trailing);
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
    writer.start = NULL;
    assert(sci2_write(&writer, &card, 0, 1, source) == SCI2_ARGUMENT);
    writer.start = start;
    writer.finish = NULL;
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
    for (enum mode mode = PIO; mode <= PIPELINE; ++mode) {
        success(mode, false);
        success(mode, true);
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
    }
    const enum fault fatal[] = {NO_SELECT, NO_RELEASE, NO_TRAILING, NO_COMMAND_REPLY,
        NO_DATA_REPLY, BAD_RESPONSE, STUCK_BUSY, STUCK_STOP, BAD_STOP};
    for (unsigned i = 0; i < sizeof fatal / sizeof fatal[0]; ++i)
        reject(PIPELINE, 3, fatal[i], SCI2_POISONED);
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
    puts("SCI2 SD writes, sync, DMA overlap, SPI framing and fault handling passed");
}
