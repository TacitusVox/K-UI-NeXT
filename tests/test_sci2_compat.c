/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by TacitusVox
 *
 * The original SCI microSD calls on top of SCI2, against a behavioural SPI
 * card with a RAM disk. The card checks every command CRC, requires CMD12
 * after every CMD18 and refuses a deselect in the middle of a stream.
 */
#include "compat.h"
#include "reader.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

void kui_sci2_sd_test_reset(void);

enum { BLOCKS = 4096, QUEUE = 600 };
enum mode { IDLE, WRITE_TOKEN, WRITE_DATA };

struct card {
    uint8_t disk[BLOCKS][512];
    uint8_t queue[QUEUE], frame[6], incoming[514];
    unsigned head, tail, left, got;
    uint32_t sector, index, fill;
    enum mode mode;
    bool sdsc, selected, fast, idle, app, streaming, moving, multi, opened;
    unsigned init_polls;
    /* Counters and injected faults. */
    unsigned opens, closes, cmd17, cmd18, cmd12, cmd24, cmd25, cmd13, starts, speedups;
    uint32_t flip_lba, bad_token_lba;
    bool flip, bad_token, reject_write, close_fails;
    unsigned fail_after; /* Exchanges until one fails, zero disables. */
    uint8_t *wire;
    uint32_t size;
    uint16_t crc;
};
static struct card m;

static uint8_t pattern(uint32_t lba, unsigned i) {
    return (uint8_t)(lba * 31 + i * 5 + (lba >> 7) + 1);
}

static uint16_t crc16(const uint8_t *p, unsigned n) {
    uint16_t crc = 0;
    for (unsigned i = 0; i < n; ++i) {
        crc ^= (uint16_t)(p[i] << 8);
        for (unsigned j = 0; j < 8; ++j)
            crc = (uint16_t)((crc << 1) ^ ((crc & 0x8000) ? 0x1021 : 0));
    }
    return crc;
}

static uint8_t crc7(const uint8_t *p) {
    uint64_t bits = 0;
    for (unsigned i = 0; i < 5; ++i) bits = (bits << 8) | p[i];
    bits <<= 7;
    for (int i = 39; i >= 0; --i)
        if (bits & (UINT64_C(0x80) << i)) bits ^= UINT64_C(0x89) << i;
    return (uint8_t)((bits << 1) | 1);
}

static void push(uint8_t b) {
    assert(m.tail < QUEUE);
    m.queue[m.tail++] = b;
}

static void push_block(const uint8_t *data, unsigned n) {
    uint16_t crc = crc16(data, n);
    push(0xff);
    push(0xfe);
    for (unsigned i = 0; i < n; ++i) push(data[i]);
    push((uint8_t)(crc >> 8));
    push((uint8_t)crc);
}

/* One byte of a CMD18 stream: one fill byte, token, data, CRC16. */
static uint8_t stream_byte(void) {
    if (m.sector >= BLOCKS) return 0xff;
    if (m.fill) {
        --m.fill;
        return 0xff;
    }
    uint32_t i = m.index++;
    if (i == 0)
        return m.bad_token && m.sector == m.bad_token_lba ? 0x09 : 0xfe;
    if (i <= 512) {
        uint8_t b = m.disk[m.sector][i - 1];
        if (i == 1) m.crc = crc16(m.disk[m.sector], 512);
        if (m.flip && m.sector == m.flip_lba && i == 200) b ^= 0x10;
        return b;
    }
    if (i == 513) return (uint8_t)(m.crc >> 8);
    m.index = 0;
    m.fill = 1;
    ++m.sector;
    return (uint8_t)m.crc;
}

static uint32_t address(uint32_t arg) {
    if (!m.sdsc) return arg;
    assert(arg % 512 == 0);
    return arg >> 9;
}

static void execute(void) {
    unsigned cmd = m.frame[0] & 63;
    uint32_t arg = ((uint32_t)m.frame[1] << 24) | ((uint32_t)m.frame[2] << 16) |
                   ((uint32_t)m.frame[3] << 8) | m.frame[4];
    assert(m.frame[5] == crc7(m.frame));
    bool app = m.app;
    m.app = false;
    m.head = m.tail = 0;
    push(0xff); /* CMD12's stuff byte, or one byte of response delay. */
    if (cmd == 12) {
        assert(m.streaming);
        ++m.cmd12;
        m.streaming = false;
        push(0);
        push(0); /* Busy for one byte. */
        return;
    }
    assert(!m.streaming && m.mode == IDLE);
    switch (cmd) {
    case 0:
        m.idle = true;
        m.init_polls = 0;
        push(1);
        break;
    case 8:
        if (m.sdsc) { push(5); break; }
        push(1); push(0); push(0); push(1); push(0xaa);
        break;
    case 55:
        m.app = true;
        push(m.idle);
        break;
    case 41:
        assert(app && arg == (m.sdsc ? 0u : 0x40000000u));
        if (++m.init_polls >= 3) m.idle = false;
        push(m.idle);
        break;
    case 58:
        push(0); push(m.sdsc ? 0x80 : 0xc0); push(0xff); push(0x80); push(0);
        break;
    case 16:
        assert(m.sdsc && arg == 512);
        push(0);
        break;
    case 59:
        assert(arg == 1);
        push(0);
        break;
    case 9: {
        uint8_t csd[16] = {0};
        csd[5] = 9;
        if (m.sdsc) { csd[7] = 3; csd[8] = 0xc0; csd[9] = 3; } /* 16 << 8 blocks */
        else { csd[0] = 0x40; csd[9] = BLOCKS / 1024 - 1; }
        push(0);
        push_block(csd, 16);
        break;
    }
    case 13:
        ++m.cmd13;
        push(0); push(0);
        break;
    case 17: {
        ++m.cmd17;
        uint32_t lba = address(arg);
        assert(lba < BLOCKS && m.fast);
        uint8_t data[512];
        memcpy(data, m.disk[lba], 512);
        push(0);
        push_block(data, 512);
        if (m.flip && lba == m.flip_lba) m.queue[m.tail - 300] ^= 0x10;
        break;
    }
    case 18:
        ++m.cmd18;
        assert(m.fast);
        m.sector = address(arg);
        assert(m.sector < BLOCKS);
        m.index = 0;
        m.fill = 1;
        m.streaming = true;
        push(0);
        break;
    case 24:
    case 25:
        if (cmd == 24) ++m.cmd24; else ++m.cmd25;
        m.sector = address(arg);
        assert(m.sector < BLOCKS && m.fast);
        m.multi = cmd == 25;
        m.mode = WRITE_TOKEN;
        push(0);
        break;
    default:
        assert(!"unexpected command");
    }
}

static bool select_card(void *ctx, bool selected) {
    (void)ctx;
    assert(m.opened && !m.moving);
    /* A card left streaming or mid-write was abandoned, never released. */
    if (!selected && m.selected && !m.fail_after)
        assert(!m.streaming && m.mode == IDLE && !m.left);
    m.selected = selected;
    if (!selected) { m.head = m.tail = 0; m.left = 0; }
    return true;
}

static bool set_speed(void *ctx, bool fast) {
    (void)ctx;
    assert(m.opened && !m.selected);
    if (fast && !m.fast) ++m.speedups;
    m.fast = fast;
    return true;
}

static bool exchange(void *ctx, uint8_t tx, uint8_t *rx) {
    (void)ctx;
    assert(m.opened && !m.moving && rx);
    if (m.fail_after && !--m.fail_after) {
        m.fail_after = 1; /* Stay failed, like a poisoned port. */
        return false;
    }
    *rx = 0xff;
    if (!m.selected) return true;
    if (m.mode == WRITE_DATA) {
        m.incoming[m.got++] = tx;
        if (m.got < 514) return true;
        bool good = crc16(m.incoming, 512) ==
                    (uint16_t)((m.incoming[512] << 8) | m.incoming[513]) && !m.reject_write;
        if (good) {
            assert(m.sector < BLOCKS);
            memcpy(m.disk[m.sector++], m.incoming, 512);
        }
        m.head = m.tail = 0;
        push(good ? 0xe5 : 0xeb);
        push(0); /* Busy for one byte. */
        m.mode = m.multi && good ? WRITE_TOKEN : IDLE;
        return true;
    }
    if (m.left) {
        m.frame[6 - m.left] = tx;
        if (!--m.left) execute();
        return true;
    }
    if ((tx & 0xc0) == 0x40) {
        m.frame[0] = tx;
        m.left = 5;
        return true;
    }
    if (m.mode == WRITE_TOKEN && tx != 0xff) {
        if (tx == 0xfd) {
            assert(m.multi);
            m.mode = IDLE;
            m.head = m.tail = 0;
            push(0xff);
            push(0);
        } else {
            assert(tx == (m.multi ? 0xfc : 0xfe));
            m.mode = WRITE_DATA;
            m.got = 0;
        }
        return true;
    }
    assert(tx == 0xff);
    if (m.head < m.tail) *rx = m.queue[m.head++];
    else if (m.streaming) *rx = stream_byte();
    return true;
}

static bool start(void *ctx, uint8_t *wire, uint32_t size) {
    (void)ctx;
    assert(m.selected && m.streaming && !m.moving && m.index == 1 && m.head == m.tail);
    assert(!((uintptr_t)wire % 32) && !(size % 32));
    ++m.starts;
    m.moving = true;
    m.wire = wire;
    m.size = size;
    return true;
}

static enum sci2_result finish(void *ctx) {
    (void)ctx;
    assert(m.moving);
    m.moving = false;
    for (uint32_t i = 0; i < m.size; ++i) {
        uint8_t b = stream_byte(), raw = 0;
        for (unsigned bit = 0; bit < 8; ++bit) raw |= (uint8_t)(((b >> bit) & 1u) << (7 - bit));
        m.wire[i] = raw;
    }
    /* The receiver stops on an overrun, which costs two more bytes. */
    (void)stream_byte();
    (void)stream_byte();
    return SCI2_OK;
}

static bool with_dma;
static bool port_open(void *ctx, struct sci2_io *out) {
    (void)ctx;
    assert(!m.opened);
    m.opened = true;
    m.fast = false;
    ++m.opens;
    *out = (struct sci2_io){ .select = select_card, .fast = set_speed, .exchange = exchange };
    if (with_dma) { out->start = start; out->finish = finish; }
    return true;
}
static bool port_close(void *ctx) {
    (void)ctx;
    assert(m.opened && !m.selected);
    m.opened = false;
    ++m.closes;
    return !m.close_fails;
}
static const char *port_fault(void *ctx) { (void)ctx; return "model restore"; }
static const struct kui_sci2_sd_port port = { 0, port_open, port_close, port_fault };

static struct kui_loader_sd sd;
static _Alignas(32) uint8_t slots[SCI2_SLOT_BYTES(8)];
static uint8_t buffer[64 * 512];

static void power_on(bool sdsc, bool dma) {
    kui_sci2_sd_test_reset();
    memset(&m, 0, sizeof m);
    m.sdsc = sdsc;
    with_dma = dma;
    for (uint32_t lba = 0; lba < BLOCKS; ++lba)
        for (unsigned i = 0; i < 512; ++i) m.disk[lba][i] = pattern(lba, i);
    assert(kui_sci2_sd_acquire() == KUI_LOADER_SD_UNSUPPORTED);
    assert(kui_sci2_sd_set_port(&port));
    if (dma) assert(kui_sci2_sd_set_slots(slots, sizeof slots, 8));
    assert(kui_sci2_sd_acquire() == KUI_LOADER_SD_OK);
    assert(kui_sci2_sd_acquire() == KUI_LOADER_SD_NOT_READY);
    assert(!kui_sci2_sd_set_port(&port) && !kui_sci2_sd_set_slots(NULL, 0, 0));
    assert(kui_sci2_sd_healthy() && !kui_sci2_sd_faulted());
    assert(kui_sci2_sd_init(&sd) == KUI_LOADER_SD_OK);
    assert(sd.ready && !sd.slow && sd.blocks == BLOCKS && sd.high_capacity == !sdsc);
    assert(m.fast && !m.selected);
}

static void expect_blocks(const uint8_t *data, uint32_t lba, uint32_t count) {
    for (uint32_t b = 0; b < count; ++b)
        assert(!memcmp(data + (size_t)b * 512, m.disk[lba + b], 512));
}

static void reads(bool sdsc) {
    power_on(sdsc, false);
    assert(kui_sci2_sd_read(&sd, 5, 1, buffer) == KUI_LOADER_SD_OK);
    expect_blocks(buffer, 5, 1);
    assert(kui_sci2_sd_read(&sd, BLOCKS - 3, 3, buffer) == KUI_LOADER_SD_OK);
    expect_blocks(buffer, BLOCKS - 3, 3);
    assert(m.cmd17 == 4 && !m.cmd18 && sd.last_command == 17 && !sd.last_response);
    assert(kui_sci2_sd_read_multi(&sd, 7, 9, buffer) == KUI_LOADER_SD_OK);
    expect_blocks(buffer, 7, 9);
    assert(m.cmd18 == 1 && m.cmd12 == 1 && sd.last_command == 18);

    assert(kui_sci2_sd_read(&sd, 0, 0, buffer) == KUI_LOADER_SD_ARGUMENT);
    assert(kui_sci2_sd_read(&sd, 0, 129, buffer) == KUI_LOADER_SD_ARGUMENT);
    assert(kui_sci2_sd_read(&sd, 0, 1, NULL) == KUI_LOADER_SD_ARGUMENT);
    assert(kui_sci2_sd_read(&sd, BLOCKS, 1, buffer) == KUI_LOADER_SD_RANGE);
    assert(kui_sci2_sd_read_multi(&sd, BLOCKS - 1, 2, buffer) == KUI_LOADER_SD_RANGE);
    assert(m.cmd17 == 4 && m.cmd18 == 1 && kui_sci2_sd_healthy());
    kui_sci2_sd_release();
    assert(!kui_sci2_sd_healthy() && !kui_sci2_sd_faulted() && !kui_sci2_sd_release_problem());
}

static void streams(void) {
    power_on(false, false);
    struct kui_loader_sd_stream st = {0};
    assert(kui_sci2_sd_stream_start(&sd, &st, 10, 4) == KUI_LOADER_SD_OK);
    assert(st.active && st.remaining == 4 && st.next_lba == 10);
    assert(kui_sci2_sd_stream_start(&sd, &st, 10, 4) == KUI_LOADER_SD_ARGUMENT);
    for (unsigned i = 0; i < 4; ++i) {
        assert(st.active && !m.cmd12);
        assert(kui_sci2_sd_stream_next(&sd, &st, buffer) == KUI_LOADER_SD_OK);
        expect_blocks(buffer, 10 + i, 1);
        assert(st.next_lba == 11 + i);
    }
    assert(!st.active && m.cmd12 == 1 && !m.selected);
    assert(kui_sci2_sd_stream_next(&sd, &st, buffer) == KUI_LOADER_SD_ARGUMENT);
    assert(kui_sci2_sd_stream_stop(&sd, &st) == KUI_LOADER_SD_OK && m.cmd12 == 1);

    /* Early stop, then an ordinary read on the same lease. */
    assert(kui_sci2_sd_stream_start(&sd, &st, 20, 8) == KUI_LOADER_SD_OK);
    assert(kui_sci2_sd_stream_next(&sd, &st, buffer) == KUI_LOADER_SD_OK);
    assert(kui_sci2_sd_stream_next(&sd, &st, buffer) == KUI_LOADER_SD_OK);
    expect_blocks(buffer, 21, 1);
    assert(kui_sci2_sd_stream_stop(&sd, &st) == KUI_LOADER_SD_OK);
    assert(!st.active && m.cmd12 == 2 && !m.selected && sd.ready);
    assert(kui_sci2_sd_read(&sd, 3, 1, buffer) == KUI_LOADER_SD_OK);

    /* A stream left open is stopped by release. */
    assert(kui_sci2_sd_stream_start(&sd, &st, 30, 8) == KUI_LOADER_SD_OK);
    kui_sci2_sd_release();
    assert(m.cmd12 == 3 && !m.selected && !kui_sci2_sd_faulted());
    assert(kui_sci2_sd_stream_next(&sd, &st, buffer) == KUI_LOADER_SD_NOT_READY && !st.active);

    /* CRC failure in the middle: reported, stopped, card still usable. */
    assert(kui_sci2_sd_acquire() == KUI_LOADER_SD_OK);
    m.flip = true;
    m.flip_lba = 41;
    assert(kui_sci2_sd_stream_start(&sd, &st, 40, 4) == KUI_LOADER_SD_OK);
    assert(kui_sci2_sd_stream_next(&sd, &st, buffer) == KUI_LOADER_SD_OK);
    assert(kui_sci2_sd_stream_next(&sd, &st, buffer) == KUI_LOADER_SD_CRC);
    assert(!st.active && m.cmd12 == 4 && sd.ready && kui_sci2_sd_healthy());
    m.flip = false;
    assert(kui_sci2_sd_read_multi(&sd, 40, 4, buffer) == KUI_LOADER_SD_OK);
    expect_blocks(buffer, 40, 4);

    /* A wrong token needs a new init, and gets one on the same lease. */
    m.bad_token = true;
    m.bad_token_lba = 51;
    assert(kui_sci2_sd_stream_start(&sd, &st, 50, 4) == KUI_LOADER_SD_OK);
    assert(kui_sci2_sd_stream_next(&sd, &st, buffer) == KUI_LOADER_SD_TOKEN);
    assert(!st.active && !sd.ready && kui_sci2_sd_healthy());
    m.bad_token = false;
    assert(kui_sci2_sd_read(&sd, 50, 1, buffer) == KUI_LOADER_SD_NOT_READY);
    assert(kui_sci2_sd_init(&sd) == KUI_LOADER_SD_OK);
    assert(kui_sci2_sd_read(&sd, 50, 1, buffer) == KUI_LOADER_SD_OK);
    kui_sci2_sd_release();
}

static void leases(void) {
    power_on(false, false);
    assert(m.speedups == 1);
    kui_sci2_sd_release();
    assert(m.closes == 1);
    assert(kui_sci2_sd_read(&sd, 1, 1, buffer) == KUI_LOADER_SD_TIMEOUT && !m.cmd17);
    /* The card stays initialized. Only the port returns to full speed. */
    assert(kui_sci2_sd_acquire() == KUI_LOADER_SD_OK);
    assert(m.opens == 2 && m.fast && m.speedups == 2 && sd.ready);
    assert(kui_sci2_sd_read(&sd, 1, 1, buffer) == KUI_LOADER_SD_OK);
    expect_blocks(buffer, 1, 1);
    kui_sci2_sd_shutdown(&sd);
    assert(!sd.ready && m.closes == 2 && !kui_sci2_sd_healthy());
    assert(kui_sci2_sd_acquire() == KUI_LOADER_SD_OK);
    assert(kui_sci2_sd_read(&sd, 1, 1, buffer) == KUI_LOADER_SD_NOT_READY);
    assert(kui_sci2_sd_init(&sd) == KUI_LOADER_SD_OK);
    kui_sci2_sd_release();
}

static void writes(bool sdsc) {
    power_on(sdsc, false);
    for (unsigned i = 0; i < 5 * 512; ++i) buffer[i] = (uint8_t)(i * 13 + 7);
    assert(kui_sci2_sd_write(&sd, 100, 1, buffer) == KUI_LOADER_SD_OK);
    assert(m.cmd24 == 1 && m.cmd13 == 1 && sd.last_command == 24 && !m.selected);
    assert(!memcmp(m.disk[100], buffer, 512));
    assert(kui_sci2_sd_write(&sd, 200, 5, buffer) == KUI_LOADER_SD_OK);
    assert(m.cmd25 == 1 && m.cmd13 == 2 && sd.last_command == 25);
    assert(!memcmp(m.disk[200], buffer, 5 * 512));
    assert(m.disk[199][0] == pattern(199, 0) && m.disk[205][0] == pattern(205, 0));
    assert(kui_sci2_sd_sync(&sd) == KUI_LOADER_SD_OK && m.cmd13 == 3);
    assert(kui_sci2_sd_read_multi(&sd, 200, 5, buffer + 8 * 512) == KUI_LOADER_SD_OK);
    assert(!memcmp(buffer, buffer + 8 * 512, 5 * 512));
    assert(kui_sci2_sd_write(&sd, BLOCKS - 1, 2, buffer) == KUI_LOADER_SD_RANGE);
    assert(kui_sci2_sd_write(&sd, 0, 0, buffer) == KUI_LOADER_SD_ARGUMENT);

    /* A rejected block ends the session for this card. No replay. */
    m.reject_write = true;
    assert(kui_sci2_sd_write(&sd, 300, 1, buffer) == KUI_LOADER_SD_CRC);
    assert(!sd.ready && m.cmd24 == 2 && m.disk[300][0] == pattern(300, 0));
    assert(kui_sci2_sd_sync(&sd) == KUI_LOADER_SD_NOT_READY);
    m.reject_write = false;
    assert(kui_sci2_sd_healthy());
    assert(kui_sci2_sd_init(&sd) == KUI_LOADER_SD_OK);
    assert(kui_sci2_sd_write(&sd, 300, 1, buffer) == KUI_LOADER_SD_OK);
    kui_sci2_sd_release();
}

static void faults(void) {
    /* A read CRC error leaves the card ready. */
    power_on(false, false);
    m.flip = true;
    m.flip_lba = 9;
    assert(kui_sci2_sd_read(&sd, 9, 1, buffer) == KUI_LOADER_SD_CRC);
    assert(sd.ready && kui_sci2_sd_healthy() && sd.last_response == 0xff);
    assert(kui_sci2_sd_last() == SCI2_CRC);
    m.flip = false;
    assert(kui_sci2_sd_read(&sd, 9, 1, buffer) == KUI_LOADER_SD_OK);

    /* A failed byte transfer poisons SCI2. The layer stays quarantined. */
    m.fail_after = 100;
    assert(kui_sci2_sd_read(&sd, 9, 1, buffer) == KUI_LOADER_SD_TIMEOUT);
    assert(!sd.ready && !kui_sci2_sd_healthy() && kui_sci2_sd_faulted());
    assert(kui_sci2_sd_quarantined() && kui_sci2_sd_release_problem());
    assert(kui_sci2_sd_read(&sd, 9, 1, buffer) == KUI_LOADER_SD_NOT_READY);
    assert(kui_sci2_sd_init(&sd) == KUI_LOADER_SD_TIMEOUT);
    m.fail_after = 0;
    m.selected = false;
    kui_sci2_sd_release();
    assert(kui_sci2_sd_faulted());
    assert(kui_sci2_sd_acquire() == KUI_LOADER_SD_TIMEOUT && m.opens == 1);
    assert(!kui_sci2_sd_set_port(NULL));

    /* A port that cannot be restored is quarantined as well. */
    power_on(false, false);
    m.close_fails = true;
    kui_sci2_sd_release();
    assert(kui_sci2_sd_faulted() && kui_sci2_sd_quarantined());
    assert(!strcmp(kui_sci2_sd_release_problem(), "model restore"));
    assert(kui_sci2_sd_acquire() == KUI_LOADER_SD_TIMEOUT);
}

static void captures(void) {
    power_on(false, true);
    assert(kui_sci2_sd_read_multi(&sd, 100, 40, buffer) == KUI_LOADER_SD_OK);
    expect_blocks(buffer, 100, 40);
    assert(m.starts == 5 && m.cmd18 == 5 && m.cmd12 == 5);
    /* The final sector of the card is never clocked by a capture. */
    assert(kui_sci2_sd_read_multi(&sd, BLOCKS - 9, 9, buffer) == KUI_LOADER_SD_OK);
    expect_blocks(buffer, BLOCKS - 9, 9);
    assert(kui_sci2_sd_read_multi(&sd, 64, 1, buffer) == KUI_LOADER_SD_OK);
    expect_blocks(buffer, 64, 1);
    assert(kui_sci2_sd_read(&sd, 65, 2, buffer) == KUI_LOADER_SD_OK);
    expect_blocks(buffer, 65, 2);
    unsigned before = m.starts;
    m.flip = true;
    m.flip_lba = 503;
    assert(kui_sci2_sd_read_multi(&sd, 500, 8, buffer) == KUI_LOADER_SD_CRC);
    assert(m.starts == before + 1 && sd.ready && kui_sci2_sd_healthy() && !m.selected);
    m.flip = false;
    assert(kui_sci2_sd_read_multi(&sd, 500, 8, buffer) == KUI_LOADER_SD_OK);
    expect_blocks(buffer, 500, 8);
    /* Streams and writes share the lease with captures. */
    struct kui_loader_sd_stream st = {0};
    assert(kui_sci2_sd_stream_start(&sd, &st, 600, 2) == KUI_LOADER_SD_OK);
    assert(kui_sci2_sd_stream_next(&sd, &st, buffer) == KUI_LOADER_SD_OK);
    assert(kui_sci2_sd_stream_next(&sd, &st, buffer) == KUI_LOADER_SD_OK);
    expect_blocks(buffer, 601, 1);
    assert(kui_sci2_sd_write(&sd, 700, 3, buffer) == KUI_LOADER_SD_OK);
    assert(kui_sci2_sd_read_multi(&sd, 700, 3, buffer + 4 * 512) == KUI_LOADER_SD_OK);
    assert(!memcmp(buffer, buffer + 4 * 512, 3 * 512));
    kui_sci2_sd_release();
    assert(!kui_sci2_sd_faulted());
}

int main(void) {
    reads(false);
    reads(true);
    streams();
    leases();
    writes(false);
    writes(true);
    faults();
    captures();
    puts("SCI2 compatibility layer passed");
    return 0;
}
