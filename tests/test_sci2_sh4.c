/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by TacitusVox
 * Host model of the standalone SH-4 transport.
 * Compile this translation unit alone to substitute the physical bus. */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define SCI2_MMIO_TEST
static uint8_t r8(uint32_t);
static uint16_t r16(uint32_t);
static uint32_t r32(uint32_t);
static void w8(uint32_t, uint8_t);
static void w16(uint32_t, uint16_t);
static void w32(uint32_t, uint32_t);
static uint32_t block_irqs(void);
static void unblock_irqs(uint32_t);
static uint32_t p1_address(const uint8_t *);
static void invalidate(uint8_t *, uint32_t);
static void writeback(const uint8_t *, uint32_t);
static void tx_guard(void);
static void standby_pause(void);
static void settle(bool);
#include "../src/experimental/sci2/sh4.c"

enum { CAP = 69632, PHYS = 0x0c110000 };
static _Alignas(32) uint8_t slot[CAP];
static struct sci2_sh4 port;
static struct sci2_io bus;

static struct {
    uint8_t sci[8], stb, input, response, sent, wr_seen;
    const uint8_t *replies;
    unsigned reply_count, overrun_byte, stall_byte;
    uint16_t pa, iprb, gpio;
    uint32_t dma[17], pctra, addr;
    unsigned reads, stores, polls, invalidations, pauses, resets, sent_count;
    unsigned overrun_at, moved, pending;
    unsigned writebacks, early_writebacks, dma_stores;
    unsigned tx_starts, tx_guards, tx_drain, tx_cuts, tx_moved;
    unsigned imask, irq_delivered, irq_during_tx;
    bool irq_pending;
    bool no_tx, no_duplex, no_drain, late_error, bad_save, bad_source_once;
    bool blocked, stuck, no_resume, no_stop, bad_reset, bad_pin, read_rdr, drop_tail;
    uint8_t ram[CAP], sent_sector[515];
} m;

/* A pending priority-13 interrupt can run as soon as both SR.BL and
 * SR.IMASK permit it. Hardware continues to shift bytes under IMASK. */
static void dispatch_irq(void) {
    if (!m.irq_pending || m.blocked || m.imask >= 0xd0u) return;
    m.irq_pending = false;
    ++m.irq_delivered;
    if (m.sci[2] == TRANSMIT || (m.dma[7] & DMAC_ENABLE)) ++m.irq_during_tx;
}

static uint32_t block_irqs(void) {
    assert(!m.blocked);
    m.blocked = true;
    return 0x40000000u | m.imask;
}

static void unblock_irqs(uint32_t sr) {
    assert(m.blocked && (sr & ~0xf0u) == 0x40000000u);
    m.imask = sr & 0xf0u;
    m.blocked = false;
    dispatch_irq();
}

static uint32_t p1_address(const uint8_t *p) {
    assert(p >= slot && p < slot + CAP);
    return m.addr + (uint32_t)(p - slot);
}

static void invalidate(uint8_t *p, uint32_t n) {
    assert(!m.blocked && p == slot && n <= CAP && !(n & 31));
    ++m.invalidations;
    memcpy(p, m.ram, n);
}

static void writeback(const uint8_t *p, uint32_t span) {
    assert(!m.blocked && (span == 512 || span == 544));
    assert(p >= slot && p <= slot + CAP - span && !((p - slot) & 31));
    if (m.sci[2] == TRANSMIT) {
        uint32_t src = PHYS + (uint32_t)(p - slot);
        assert(span == 544 && port.active && port.size == 515);
        assert(src + span <= port.physical || src >= port.physical + span);
        ++m.early_writebacks;
    }
    ++m.writebacks;
    memcpy(m.ram + (p - slot), p, span);
}

static void tx_guard(void) {
    assert(!m.blocked && m.sci[2] == 0xa0 && m.sci[4] == 0x84);
    assert(m.imask == 0xf0u);
    assert(m.dma[7] == 0x1813 && !m.tx_drain);
    ++m.tx_guards;
    if (m.late_error) m.sci[4] |= 0x20;
}

static void standby_pause(void) {
    assert(m.blocked);
    ++m.pauses;
}

static void settle(bool fast) {
    assert(!m.sci[2] && m.sci[1] == (fast ? 0 : 31));
}

/* One serial character per status observation. CPU polling is incidental,
 * the same function advances wire time with no driver call in progress. */
static void tick(void) {
    if (m.stuck || m.blocked) return;
    ++m.polls;
    if (m.pending && !--m.pending) {
        m.sci[5] = m.response;
        m.sci[4] = 0xc4;
        if (m.sent_count == m.overrun_byte) m.sci[4] |= ORER;
    }
    if (m.sci[2] == 0xa0) {
        /* DMA finishes with one byte queued and another still shifting.
         * TDRE and TEND must rise separately, both later than TE. */
        if (m.tx_drain && !m.no_drain)
            m.sci[4] |= --m.tx_drain ? 0x80 : 0x04;
        if (m.dma[7] != 0x1811 || !m.dma[6] || m.dma[16] != 0x8201) return;
        assert(m.dma[4] >= PHYS && m.dma[4] - PHYS < CAP);
        assert(m.tx_moved < sizeof m.sent_sector);
        assert(!m.sci[1] && !(m.pa & 128) && m.dma[5] == 0x1fe0000c);
        m.sci[3] = m.ram[m.dma[4]++ - PHYS];
        m.sent_sector[m.tx_moved++] = m.sci[3];
        m.sci[4] &= (uint8_t)~0x84;
        if (!--m.dma[6]) {
            m.dma[7] |= 2;
            m.tx_drain = 2;
        }
        return;
    }
    if (m.sci[2] != 0x50 || (m.sci[4] & 0x20)) return;
    assert(m.sci[7] == 0x83 && !m.sci[1] && !(m.pa & 128));
    if (m.sci[4] & 0x40) {
        m.sci[4] |= 0x20;
        return;
    }
    m.sci[4] |= 0x40;
    m.sci[5] = (uint8_t)(19u + m.moved * 13u);
    if (m.dma[7] == 0x4911 && m.moved != m.overrun_at &&
        m.dma[4] == 0x1fe00014 && m.dma[16] == 0x8201) {
        assert(m.dma[5] == PHYS + m.moved && m.moved < CAP && m.dma[6]);
        m.ram[m.moved++] = m.sci[5];
        m.sci[4] &= 0xbfu;
        ++m.dma[5];
        if (!--m.dma[6]) m.dma[7] |= 2;
    }
}

static uint8_t r8(uint32_t a) {
    ++m.reads;
    if (a == 0xffc00004u) return m.stb;
    assert(!(m.stb & 1) && a >= 0xffe00000u && a <= 0xffe0001cu && !(a & 3));
    if (a == 0xffe00010u) {
        if (m.replies && m.pending) assert(!m.blocked);
        tick();
        m.wr_seen = m.sci[4];
    }
    if (a == 0xffe00014u) m.read_rdr = true;
    if (a == 0xffe0001cu)
        return (uint8_t)((m.sci[7] & 0x8a) | (m.input & 5));
    return m.sci[(a >> 2) & 7];
}

static void w8(uint32_t a, uint8_t v) {
    ++m.stores;
    if (a == 0xffc00004u) {
        assert(m.blocked && (m.pa & 0x80) && !m.sci[2]);
        assert((v & 0xfe) == 0x02 && m.dma[7] == 0x4000);
        if ((v & 1) ? m.no_stop : m.no_resume) return;
        if (v & 1) {
            assert(!(m.sci[4] & 0x78) && (m.read_rdr || !m.moved));
            ++m.resets;
            memset(m.sci, 0, 7); /* SPTR retained */
            m.sci[1] = m.bad_reset ? 7 : 255;
            m.sci[3] = 255;
            m.sci[4] = 0x84;
        }
        m.stb = v;
        return;
    }
    assert(!(m.stb & 1) && a >= 0xffe00000u && a <= 0xffe0001cu && !(a & 3));
    if (a == 0xffe00010u) {
        uint8_t clear = (uint8_t)(m.wr_seen & ~v & 0xf8u);
        if (m.replies && (clear & RDRF)) assert(m.read_rdr);
        m.sci[4] &= (uint8_t)~clear;
        if (clear & 128) {
            assert(m.sci[2] == 0x30 && !m.pending);
            ++m.sent_count;
            m.sent = m.sci[3];
            if (m.replies) {
                assert(m.sent_count <= m.reply_count && m.sent == 0xff && !(m.pa & CS));
                assert(m.tx_guards == m.tx_starts && !m.tx_drain);
                assert(m.dma[7] == port.channel && m.imask == port.saved_imask);
                assert(!(m.sci[4] & RDRF));
                m.read_rdr = false;
                m.response = m.replies[m.sent_count - 1];
            }
            if (m.sent_count == m.stall_byte) m.stuck = true;
            m.sci[4] &= 0xfbu;
            m.pending = 2;
        }
        m.wr_seen = 0;
        return;
    }
    if (a == 0xffe00008u && v == 0x50) {
        assert(m.blocked && m.dma[7] == 0x4911 && !(m.iprb & 240));
        assert(m.dma[4] == 0x1fe00014 && m.dma[5] == PHYS);
        assert(m.dma[6] && m.dma[6] <= CAP && m.sci[7] == 0x83);
        m.moved = 0;
        m.read_rdr = false;
    }
    if (a == 0xffe00008u && v == 0xa0) {
        assert(m.blocked && !m.sci[2] && !(m.iprb & 240));
        assert(m.sci[4] == 0x84 && !m.sci[7] && m.writebacks > m.tx_starts);
        assert(m.dma[7] == 0x1811 && (m.dma[6] == 512 || m.dma[6] == 515));
        assert(m.dma[5] == 0x1fe0000c && !(m.dma[4] & 31));
        assert(m.dma[4] >= PHYS && m.dma[4] - PHYS <= CAP - m.dma[6]);
        if (m.no_tx) return;
        m.tx_moved = 0;
        ++m.tx_starts;
    }
    if (a == 0xffe00008u && !v && m.sci[2] == 0xa0 && m.tx_guards < m.tx_starts)
        ++m.tx_cuts;
    if (a == 0xffe00008u && v == 0x30 && m.no_duplex) return;
    if (a == 0xffe00008u && !v && m.drop_tail)
        m.sci[4] &= (uint8_t)~RDRF;
    if (a == 0xffe0001cu && v == 0x83) {
        assert(m.sci[2] == 0x30);
        if (m.bad_pin) return;
    }
    m.sci[(a >> 2) & 7] = v;
}

static uint16_t r16(uint32_t a) {
    ++m.reads;
    if (a == 0xffd00008u) return m.iprb;
    if (a == 0xff800048u) return m.gpio;
    assert(a == 0xff800030u);
    return m.pa;
}

static void w16(uint32_t a, uint16_t v) {
    assert(m.blocked);
    ++m.stores;
    if (a == 0xffd00008u) {
        assert(!((m.iprb ^ v) & 0xff0f));
        m.iprb = v;
    } else {
        assert(a == 0xff800030u && !((m.pa ^ v) & 0xff7f));
        m.pa = v;
    }
}

static uint32_t r32(uint32_t a) {
    ++m.reads;
    if (a == 0xff80002cu) return m.pctra;
    /* The Holly-owned channel 0 range is off limits even for reads. */
    assert(!(m.stb & 16) && a >= 0xffa00010u && a <= 0xffa00040u && !(a & 3));
    if (a == SAR && m.bad_source_once) {
        m.bad_source_once = false;
        return m.dma[4] + 1;
    }
    return m.dma[(a & 255) >> 2];
}

static void w32(uint32_t a, uint32_t v) {
    assert(m.blocked);
    ++m.stores;
    if (a == 0xff80002cu) {
        assert(!((m.pctra ^ v) & ~0xc000u) && (m.pa & 128));
        m.pctra = v;
        return;
    }
    assert(!(m.stb & 16) && a >= 0xffa00010u && a <= 0xffa0001cu && !(a & 3));
    assert(a == 0xffa0001cu || !(m.dma[7] & 1));
    ++m.dma_stores;
    if (m.sci[2] == DUPLEX) {
        /* Between transfers only the saved descriptor may be restored. */
        if (a == CHCR(1)) assert(!(v & DMAC_ENABLE));
        assert(!(a == SAR && v != port.sar) && !(a == TCR && v != port.count));
    }
    if (a == 0xffa00010u && v == 0x400 && m.bad_save) return;
    m.dma[(a & 255) >> 2] = v;
}

static void reset(void) {
    assert(!m.blocked);
    owner = NULL; /* Simulate a complete console restart between cases. */
    memset(&m, 0, sizeof m);
    port = (struct sci2_sh4){0};
    m.stb = 2;
    m.sci[0] = 3;
    m.sci[1] = 220;
    m.sci[3] = 0xe1;
    m.sci[4] = 0x84;
    m.sci[7] = 128;
    m.pa = 0x4163;
    m.pctra = 0x54328212;
    m.iprb = 0x9a70;
    m.dma[4] = 0x400;
    m.dma[5] = 0x500;
    m.dma[6] = 91;
    m.dma[7] = 0x4000;
    m.dma[11] = 0x1201;
    m.dma[16] = 0x8201;
    m.addr = PHYS | 0x80000000u;
    m.overrun_at = UINT32_MAX;
}

static void open_fast(void) {
    reset();
    assert(sci2_sh4_open(&port, &bus));
    assert(m.sci[1] == 31 && m.sci[2] == 0x30 && (m.pa & 128));
    assert((m.pctra & 0xc000) == 0x4000);
    assert(m.iprb == 0x9a00 && bus.fast(&port, true));
    assert(bus.select(&port, true) && !(m.pa & 128));
}

static void begin(void) {
    open_fast();
    assert(bus.start(&port, slot, 512) && !m.blocked && !m.moved);
}

static void check_poison(void) {
    assert(bus.finish(&port) == SCI2_POISONED);
    assert(port.poisoned && strcmp(sci2_sh4_fault(&port), "none"));
    unsigned n = m.stores;
    assert(!bus.select(&port, true) && !sci2_sh4_close(&port));
    assert(!sci2_sh4_open(&port, &bus) && m.stores == n);
    assert(m.invalidations == 1);
}

static void leases(void) {
    reset();
    m.stb |= 1;
    m.pa |= 128;
    m.no_resume = true;
    assert(!sci2_sh4_open(&port, &bus) && m.stb == 3 && !m.blocked);
    m.no_resume = false;
    assert(sci2_sh4_open(&port, &bus) && m.stb == 2);
    assert(sci2_sh4_close(&port) && m.stb == 3 && !m.blocked);
    for (int i = 1; i < 13; ++i) {
        reset();
        switch (i) {
        case 1: m.stb |= 16; break;
        case 2: m.dma[7] |= 1; break;
        case 3: m.dma[7] |= 2; break;
        case 4: m.dma[7] |= 4; break;
        case 5: m.dma[16] = 0; break;
        case 6: m.dma[16] |= 4; break;
        case 7: m.sci[2] = 0x30; break;
        case 8: m.sci[7] = 2; break;
        case 9: m.sci[4] |= 0x20; break;
        case 10: m.gpio = 128; break;
        case 11: m.pctra |= 0x4000; break;
        case 12: m.dma[11] = 0x4911; break;
        }
        assert(!sci2_sh4_open(&port, &bus) && !m.stores && !m.blocked);
        assert(strcmp(sci2_sh4_fault(&port), "none"));
    }
}

static void transfers(void) {
    open_fast();
    struct sci2_sh4 other = {0};
    assert(!sci2_sh4_open(&other, &bus) && !sci2_sh4_close(&other));
    uint8_t rx;
    for (unsigned tx = 0; tx < 256u; ++tx) {
        uint8_t flipped = 0;
        for (unsigned b = 0; b < 8; ++b)
            flipped = (uint8_t)((flipped << 1) | ((tx >> b) & 1u));
        m.response = (uint8_t)tx;
        assert(bus.exchange(&port, (uint8_t)tx, &rx));
        assert(m.sent == flipped && rx == flipped);
    }
    /* Bulk receive keeps the raw wire order and sends idle bytes. */
    uint8_t raw[5];
    unsigned sent = m.sent_count;
    m.response = 0x35;
    assert(bus.receive(&port, raw, sizeof raw) && m.sent_count == sent + sizeof raw);
    assert(m.sent == 0xff && !m.blocked);
    for (unsigned i = 0; i < sizeof raw; ++i) assert(raw[i] == 0x35);
    assert(bus.receive(&port, raw, 0) && m.sent_count == sent + sizeof raw);
    assert(!bus.receive(&port, NULL, 1) && !port.poisoned);
    assert(!bus.start(&port, slot + 1, 32) && !bus.start(&port, slot, 33));
    assert(!bus.start(&port, slot, 0));
    m.addr = 0x8cffffe0u;
    assert(!bus.start(&port, slot, 64));
    m.addr = PHYS | 0xa0000000u;
    assert(!bus.start(&port, slot, 32));
    m.addr = PHYS | 0x80000000u;
    assert(!m.invalidations);
    for (unsigned n = 32; n <= CAP; n += CAP - 32) {
        m.input ^= 5;
        memset(slot, 0x55, sizeof slot);
        assert(bus.start(&port, slot, n) && !m.blocked);
        assert(!bus.select(&port, false) && !bus.exchange(&port, 0, &rx));
        for (unsigned i = 0; i < n; ++i) tick();
        assert(m.moved == n && m.dma[7] == 0x4913 && !(m.sci[4] & 0x20));
        assert(bus.finish(&port) == SCI2_OK && !(m.pa & 128));
        assert(m.sci[2] == 0x30 && !m.sci[1] && m.pauses == m.resets * 2);
        for (unsigned i = 0; i < n; ++i)
            assert(slot[i] == (uint8_t)(19u + i * 13u));
        if (n < CAP) assert(slot[n] == 0x55);
        m.response = 0x27;
        assert(bus.exchange(&port, 0x4c, &rx) && rx == 0xe4);
    }
    assert(m.invalidations == 4 && m.resets == 2);
    m.iprb ^= 0x1000;
    m.pctra ^= 1;
    m.pa ^= 1;
    assert(sci2_sh4_close(&port));
    assert(m.iprb == 0x8a70 && m.pctra == 0x54328213 && m.pa == 0x41e2);
    assert(m.sci[0] == 3 && m.sci[1] == 220 && !m.sci[2] &&
           m.sci[3] == 0xe1 && m.sci[7] == 128 && m.stb == 2);
    assert(m.dma[4] == 0x400 && m.dma[5] == 0x500 && m.dma[6] == 91 &&
           m.dma[7] == 0x4000 && m.dma[11] == 0x1201);
}

static void stream_arms(void) {
    open_fast();
    assert(bus.start_stream && !bus.start_stream(&port, slot + 1, 514));
    assert(!bus.start_stream(&port, slot, 0) && !bus.start_stream(&port, slot, 513));
    assert(!bus.start_stream(&port, slot, UINT32_MAX));
    m.addr = 0x8d000000u - 10336; /* DMA fits, the appended byte does not. */
    assert(!bus.start_stream(&port, slot, 10337) && !m.invalidations);
    m.addr = PHYS | 0x80000000u;

    /* One block, 15 with one fill, 4 with seven, 20 with two. The
     * last case places the CRC tail at the start of a new cache line. */
    const unsigned lengths[] = {514, 7738, 2080, 10337};
    for (unsigned j = 0; j < sizeof lengths / sizeof lengths[0]; ++j) {
        unsigned n = lengths[j], span = (n + 31u) & ~31u;
        memset(slot, 0x55, sizeof slot);
        memset(m.ram, 0xa5, sizeof m.ram);
        assert(bus.start_stream(&port, slot, n));
        assert(m.dma[6] == n - 1 && !m.blocked);
        assert(!bus.start_stream(&port, slot, n) && !bus.start(&port, slot, 512));
        assert(bus.finish(&port) == SCI2_OK);
        assert(m.moved == n - 1 && m.read_rdr && m.resets == j + 1);
        assert(!m.blocked && !(m.pa & CS) && m.sci[2] == DUPLEX);
        for (unsigned i = 0; i < n; ++i)
            assert(slot[i] == (uint8_t)(19u + i * 13u));
        assert(m.ram[n - 1] == 0xa5 && slot[span] == 0x55);
        for (unsigned i = n; i < span; ++i) assert(slot[i] == 0xa5);
        uint8_t rx;
        m.response = 0x7f;
        assert(bus.exchange(&port, 0xff, &rx) && rx == 0xfe);
    }
    /* A following ordinary burst still discards the overrun pair. */
    slot[512] = 0x55;
    assert(bus.start(&port, slot, 512) && m.dma[6] == 512);
    assert(bus.finish(&port) == SCI2_OK && slot[512] == 0x55);
    assert(sci2_sh4_close(&port));
}

static void stream_failures(void) {
    open_fast();
    assert(bus.start_stream(&port, slot, 514));
    for (unsigned i = 0; i < 515; ++i) tick();
    assert(m.moved == 513 && (m.sci[4] & ORER));
    m.sci[4] &= (uint8_t)~RDRF;
    check_poison();
    assert(!m.read_rdr && !m.resets && !strcmp(port.fault, "Missing SCI tail"));

    open_fast();
    assert(bus.start_stream(&port, slot, 514));
    m.drop_tail = true;
    check_poison();
    assert(!m.read_rdr && !m.resets);

    open_fast();
    assert(bus.start_stream(&port, slot, 7738));
    m.overrun_at = 7736;
    check_poison();
    assert(m.moved == 7736 && !m.read_rdr && !m.resets);

    open_fast();
    assert(bus.start_stream(&port, slot, 514));
    m.no_resume = true;
    check_poison();
    assert(m.read_rdr && !slot[513]); /* Failed reset cannot publish a tail. */
}

static void transmit(void) {
    open_fast();
    assert(bus.start_stream(&port, slot, 514) && bus.finish(&port) == SCI2_OK);
    for (unsigned j = 0; j < 3; ++j) {
        uint8_t *frame = slot + (j % 2) * 544;
        for (unsigned i = 0; i < 515; ++i)
            frame[i] = (uint8_t)(i * 11 + j);
        uint8_t answer;
        assert(sci2_sh4_tx_frame(&port, frame));
        assert(port.active && !m.blocked && !m.tx_moved);
        assert(!bus.select(&port, false) && !bus.fast(&port, false));
        assert(!bus.exchange(&port, 0, &answer) && !bus.start(&port, slot, 512));
        assert(!sci2_sh4_tx_frame(&port, frame) && bus.finish(&port) == SCI2_POISONED);
        /* Exercise finishing before, at and after the last DMA request. */
        for (unsigned i = 0; i < j * 515; ++i) tick();
        if (j == 1) assert(m.dma[7] == 0x1813 && m.tx_drain == 2 && !m.sci[4]);
        assert(sci2_sh4_tx_finish(&port) == SCI2_OK);
        assert(m.tx_moved == 515 && !memcmp(frame, m.sent_sector, 515));
        assert(m.writebacks == j + 1 && m.tx_guards == j + 1 && !m.tx_cuts);
        assert(m.invalidations == 2 && m.resets == 1);
        assert(!port.active && !port.poisoned && !m.blocked && !(m.pa & 128));
        assert(m.dma[4] == 0x400 && m.dma[5] == 0x500 && m.dma[6] == 91);
        assert(m.dma[7] == 0x4000 && m.sci[2] == 0x30);
        m.response = 0xa0;
        assert(bus.exchange(&port, 0x5a, &answer) && answer == 0x05);
    }
    assert(bus.start(&port, slot, 512));
    assert(sci2_sh4_tx_finish(&port) == SCI2_POISONED);
    assert(bus.finish(&port) == SCI2_OK && m.resets == 2);
    assert(sci2_sh4_close(&port) && m.iprb == 0x9a70 && !m.sci[2]);
}

static void tx_poisoned(void) {
    assert(!m.blocked && port.poisoned && port.fault && (m.pa & 128));
    unsigned reads = m.reads, stores = m.stores;
    uint8_t reply;
    uint32_t busy;
    assert(sci2_sh4_tx_finish(&port) == SCI2_POISONED);
    assert(sci2_sh4_tx_poll(&port, 1, &busy) != SCI2_OK);
    assert(!bus.exchange(&port, 0xff, &reply));
    assert(!bus.select(&port, true) && !bus.start(&port, slot, 512));
    assert(!sci2_sh4_tx_frame(&port, slot) && !sci2_sh4_tx_prepare(&port, slot));
    assert(!sci2_sh4_close(&port));
    assert(!sci2_sh4_open(&port, &bus) && m.stores == stores && m.reads == reads);
    assert(!m.resets && !m.invalidations);
}

static void check_saved_channel(void) {
    assert(m.dma[4] == 0x400 && m.dma[5] == 0x500);
    assert(m.dma[6] == 91 && m.dma[7] == 0x4000);
}

static void tx_preemption(void) {
    /* Deliver an interrupt halfway through a frame. It must wait until
     * after disarm, then run under the caller's own mask. */
    open_fast();
    m.imask = 0x40;
    assert(sci2_sh4_tx_frame(&port, slot));
    for (unsigned i = 0; i < 257; ++i) tick();
    assert(m.tx_moved == 257 && !m.blocked);
    m.irq_pending = true;
    dispatch_irq();
    assert(m.irq_pending && !m.irq_delivered);
    assert(sci2_sh4_tx_finish(&port) == SCI2_OK);
    assert(!m.irq_pending && m.irq_delivered == 1 && !m.irq_during_tx);
    assert(m.imask == 0x40 && !m.blocked && m.tx_moved == 515);
    check_saved_channel();
    assert(sci2_sh4_close(&port));
}

static void isolated_frames(void) {
    const uint8_t replies[] = {0xa0, 0, 0xfe, 0xff, 0xa0, 0xff};
    for (unsigned mask = 0; mask <= 0xf0; mask += 0x10) {
        open_fast();
        m.replies = replies;
        m.reply_count = sizeof replies;
        uint32_t busy;
        assert(sci2_sh4_tx_poll(&port, 3, &busy) == SCI2_ARGUMENT);
        for (unsigned i = 0; i < 2; ++i) {
            /* The mask belongs to the current caller, not the lease. */
            unsigned before = i ? mask ^ 0xf0u : mask;
            m.imask = before;
            uint8_t *frame = slot + 544 * i;
            assert(sci2_sh4_tx_frame(&port, frame));
            assert(!m.blocked && m.imask == 0xf0);
            if (!i) assert(sci2_sh4_tx_prepare(&port, slot + 544));
            assert(sci2_sh4_tx_finish(&port) == SCI2_OK);
            assert(m.imask == before && !m.blocked && !port.active);
            assert(!memcmp(m.sent_sector, frame, 515) && m.tx_moved == 515);
            assert(port.prepared == (i ? 0u : m.addr + 544));
            check_saved_channel();
            uint8_t reply;
            assert(bus.exchange(&port, 0xff, &reply) && reply == 5);
            assert(sci2_sh4_tx_poll(&port, 3, &busy) == SCI2_OK && busy == (i ? 0u : 2u));
            assert(sci2_sh4_tx_poll(&port, 3, &busy) == SCI2_ARGUMENT);
            assert(m.imask == before && !m.blocked);
            check_saved_channel();
        }
        assert(m.writebacks == 2 && m.early_writebacks == 1 && m.sent_count == sizeof replies);
        assert(sci2_sh4_close(&port) && m.imask == (mask ^ 0xf0u));
    }
    /* A pending poll belongs to the selected transaction only. */
    open_fast();
    assert(sci2_sh4_tx_frame(&port, slot) && sci2_sh4_tx_finish(&port) == SCI2_OK);
    assert(bus.select(&port, false) && bus.select(&port, true));
    uint32_t busy;
    assert(sci2_sh4_tx_poll(&port, 1, &busy) == SCI2_ARGUMENT && !m.sent_count);
    assert(sci2_sh4_close(&port));
}

static void isolated_failures(void) {
    for (unsigned i = 0; i < 8; ++i) {
        open_fast();
        m.imask = 0x50;
        if (i < 2) {
            m.bad_source_once = i == 0;
            m.no_tx = i == 1;
            assert(!sci2_sh4_tx_frame(&port, slot) && !m.tx_starts);
            assert(!strcmp(port.arm_issue.site, i ? "SCR.on" : "SAR"));
        } else {
            assert(sci2_sh4_tx_frame(&port, slot) && m.imask == 0xf0);
            assert(sci2_sh4_tx_prepare(&port, slot + 544));
            if (i == 2) {
                assert(!sci2_sh4_close(&port) && m.tx_guards == 1 && !m.tx_cuts);
                check_saved_channel();
            } else {
                if (i == 3) m.no_drain = true;
                if (i == 4) m.late_error = true;
                if (i == 5) m.bad_save = true;
                if (i == 6) m.no_duplex = true;
                if (i == 7) m.dma[7] = 0x1911;
                assert(sci2_sh4_tx_finish(&port) == SCI2_POISONED);
                if (i == 3) assert(m.tx_moved == 515 && !m.tx_guards);
                if (i == 7) assert(m.dma[7] == 0x1911);
            }
        }
        assert(!m.blocked && m.imask == 0x50 && !port.prepared);
        tx_poisoned();
        assert(m.imask == 0x50);
    }
}

static void transmit_frames(void) {
    for (unsigned mode = 0; mode < 2; ++mode) {
        open_fast();
        bool early = mode != 0;
        assert(!sci2_sh4_tx_prepare(&port, slot));
        for (unsigned i = 0; i < 2 * 544; ++i) slot[i] = (uint8_t)(i * 11 + 17);
        slot[0] = slot[544] = 0x3f; /* Reversed CMD25 start token. */
        for (unsigned j = 0; j < 3; ++j) {
            uint8_t *frame = slot + (j & 1) * 544;
            uint8_t *next = slot + ((j + 1) & 1) * 544;
            unsigned stores = m.dma_stores;
            assert(sci2_sh4_tx_frame(&port, frame));
            assert(!port.prepared && m.writebacks == j + 1);
            assert(!m.blocked && m.dma[4] == PHYS + (frame - slot) && m.dma[6] == 515);
            assert(!sci2_sh4_tx_frame(&port, next) && !bus.select(&port, false));
            if (early && j < 2) {
                assert(!sci2_sh4_tx_prepare(&port, frame));
                assert(!sci2_sh4_tx_prepare(&port, slot + 512)); /* shared cache line */
                assert(!sci2_sh4_tx_prepare(&port, slot + 1));
                assert(sci2_sh4_tx_prepare(&port, next));
                assert(!sci2_sh4_tx_prepare(&port, next));
                assert(m.early_writebacks == j + 1 && m.writebacks == j + 2);
            }
            for (unsigned i = 0; i < j * 515; ++i) tick();
            assert(sci2_sh4_tx_finish(&port) == SCI2_OK);
            assert(!m.blocked && !port.active && m.tx_moved == 515 && m.sent_count == j);
            assert(!memcmp(frame, m.sent_sector, 515) && m.sci[3] == frame[514]);
            assert(m.tx_guards == j + 1 && !m.tx_cuts && m.sci[2] == DUPLEX);
            assert(!(m.pa & CS) && !m.invalidations && !m.resets);
            assert(m.dma[4] == 0x400 && m.dma[5] == 0x500);
            assert(m.dma[6] == 91 && m.dma[7] == 0x4000);
            assert(m.dma_stores - stores == 10);
            uint8_t reply;
            m.response = 0xa0;
            assert(bus.exchange(&port, 0xff, &reply) && reply == 0x05);
        }
        assert(m.writebacks == 3 && m.early_writebacks == (early ? 2u : 0u));
        assert(bus.select(&port, false));
        check_saved_channel();
        assert(bus.select(&port, true) && bus.start(&port, slot, 512));
        assert(bus.finish(&port) == SCI2_OK && sci2_sh4_close(&port));
    }
}

/* A finished frame whose successor slot is already flushed. */
static void prepared_frame(void) {
    open_fast();
    assert(sci2_sh4_tx_frame(&port, slot));
    assert(sci2_sh4_tx_prepare(&port, slot + 544));
    assert(sci2_sh4_tx_finish(&port) == SCI2_OK && port.prepared && port.poll_due);
}

static void poll_frame(const uint8_t *raw, unsigned count) {
    prepared_frame();
    m.replies = raw;
    m.reply_count = count;
}

static void tx_polls(void) {
    /* Neither partially idle byte is ready. Leave the final byte unread. */
    const uint8_t raw[] = {0xa0, 0, 0x7f, 0xfe, 0xff, 0x12};
    uint8_t first;
    uint32_t busy;
    poll_frame(raw, sizeof raw);
    assert(bus.exchange(&port, 0xff, &first) && first == 5);
    busy = UINT32_MAX;
    assert(sci2_sh4_tx_poll(&port, 4, &busy) == SCI2_OK && busy == 3);
    assert(m.sent_count == 5 && !m.blocked && !m.pending && m.sci[4] == 0x84);
    assert(port.prepared && !port.active && !port.poll_due && m.tx_guards == 1);
    assert(sci2_sh4_tx_frame(&port, slot + 544) && m.writebacks == 2);
    assert(sci2_sh4_tx_finish(&port) == SCI2_OK && !m.tx_cuts);
    assert(sci2_sh4_close(&port));
    check_saved_channel();

    const uint8_t immediate[] = {0xa0, 0xff};
    poll_frame(immediate, sizeof immediate);
    unsigned stores = m.stores;
    assert(sci2_sh4_tx_poll(NULL, 1, &busy) != SCI2_OK);
    assert(sci2_sh4_tx_poll(&port, 1, NULL) != SCI2_OK);
    assert(sci2_sh4_tx_poll(&port, 0, &busy) != SCI2_OK && m.stores == stores);
    assert(bus.exchange(&port, 0xff, &first) && first == 5);
    busy = UINT32_MAX;
    assert(sci2_sh4_tx_poll(&port, 1, &busy) == SCI2_OK && !busy && m.sent_count == 2);
    assert(sci2_sh4_tx_poll(&port, 1, &busy) != SCI2_OK);
    assert(bus.select(&port, false));
    assert(sci2_sh4_tx_poll(&port, 1, &busy) != SCI2_OK && sci2_sh4_close(&port));
    check_saved_channel();
}

static void tx_poll_errors(void) {
    const uint8_t raw[] = {0xa0, 0, 0xfe, 0xff};
    uint8_t first;
    uint32_t busy;
    for (unsigned i = 0; i < 2; ++i) {
        for (unsigned byte = 1; byte <= 3; byte += 2) {
            poll_frame(raw, sizeof raw);
            if (i) m.stall_byte = byte;
            else m.overrun_byte = byte;
            if (byte == 1) {
                assert(!bus.exchange(&port, 0xff, &first));
            } else {
                assert(bus.exchange(&port, 0xff, &first) && first == 5);
                assert(sci2_sh4_tx_poll(&port, 3, &busy) == SCI2_POISONED);
            }
            assert(m.sent_count == byte && !port.prepared);
            check_saved_channel();
            tx_poisoned();
        }
    }

    /* No dummy byte until the SCI is awake, in duplex and idle. */
    for (unsigned i = 0; i < 3; ++i) {
        prepared_frame();
        unsigned stores = m.dma_stores;
        if (i == 0) m.stb |= MSTP_SCI;
        if (i == 1) m.sci[2] = 0;
        if (i == 2) m.sci[4] |= RDRF;
        assert(sci2_sh4_tx_poll(&port, 1, &busy) == SCI2_POISONED && !m.sent_count);
        assert(m.dma_stores == stores);
        if (i) check_saved_channel();
        tx_poisoned();
    }

    /* Stop on the last busy byte, even if readiness is one byte away.
     * A foreign descriptor must not be overwritten during this abort. */
    for (unsigned lost = 0; lost < 2; ++lost) {
        poll_frame(raw, sizeof raw);
        assert(bus.exchange(&port, 0xff, &first) && first == 5);
        unsigned stores = m.dma_stores;
        if (lost) ++m.dma[4];
        assert(sci2_sh4_tx_poll(&port, 2, &busy) == SCI2_POISONED);
        assert(m.sent_count == 3 && busy == 2 && !port.prepared && stores == m.dma_stores);
        if (!lost) check_saved_channel();
        tx_poisoned();
    }
}

static void frame_releases(void) {
    prepared_frame();
    assert(sci2_sh4_close(&port) && !port.prepared);
    check_saved_channel();

    prepared_frame();
    assert(bus.select(&port, false) && !port.prepared);
    check_saved_channel();
    /* A rejected write can leave an unused prefetched frame. Its next
     * use after select must write back the new contents. */
    slot[544] ^= 0xff;
    assert(bus.select(&port, true) && sci2_sh4_tx_frame(&port, slot + 544));
    assert(m.writebacks == 3 && sci2_sh4_tx_finish(&port) == SCI2_OK);
    assert(!memcmp(m.sent_sector, slot + 544, 515) && sci2_sh4_close(&port));

    /* The prepared slot is still owned by TX. No receive may start. */
    prepared_frame();
    assert(!bus.start(&port, slot, 512));
    assert(sci2_sh4_tx_frame(&port, slot + 544) && m.writebacks == 2 && !port.prepared);
    assert(sci2_sh4_tx_finish(&port) == SCI2_OK && m.tx_moved == 515);
    check_saved_channel();
    assert(sci2_sh4_close(&port));

    prepared_frame();
    assert(sci2_sh4_tx_frame(&port, slot) && !port.prepared && m.writebacks == 3);
    assert(!sci2_sh4_close(&port) && m.tx_guards == 2 && !m.tx_cuts);
    check_saved_channel();
    tx_poisoned();

    prepared_frame();
    m.stuck = true;
    uint8_t reply;
    assert(!bus.exchange(&port, 0xff, &reply) && !port.prepared);
    check_saved_channel();
    tx_poisoned();

    prepared_frame();
    assert(!sci2_sh4_tx_frame(&port, slot + 1) && !port.prepared);
    check_saved_channel();
    tx_poisoned();
}

static void frame_failures(void) {
    open_fast();
    m.addr = 0x8d000000u - 512;
    assert(!sci2_sh4_tx_frame(&port, slot) && !m.writebacks);
    tx_poisoned();
    for (unsigned i = 0; i < 7; ++i) {
        prepared_frame();
        assert(sci2_sh4_tx_frame(&port, slot + 544));
        for (unsigned j = 0; j < 515; ++j) tick();
        assert(m.tx_drain == 2 && m.tx_moved == 515);
        switch (i) {
        case 0: m.no_drain = true; break;
        case 1: m.late_error = true; break;
        case 2: m.no_duplex = true; break;
        case 3: ++m.dma[6]; break;
        case 4: --m.dma[4]; break;
        case 5: ++m.dma[4]; break; /* extra byte */
        case 6: m.dma[7] = 0x1913; break;
        }
        assert(sci2_sh4_tx_finish(&port) == SCI2_POISONED);
        if (i == 0) assert(m.tx_guards == 1);
        if (i == 1) assert(m.tx_guards == 2);
        if (i == 2) check_saved_channel();
        if (i == 5) assert(m.dma[7] == 0x1813);
        if (i == 6) assert(m.dma[7] == 0x1913);
        tx_poisoned();
    }
}

static void frame_ownership(void) {
    /* Nobody may reprogram a changed channel, even to restore on close. */
    for (unsigned op = 0; op < 2; ++op) {
        for (unsigned i = 0; i < 9; ++i) {
            prepared_frame();
            unsigned stores = m.dma_stores;
            switch (i) {
            case 0: ++m.dma[4]; break;
            case 1: ++m.dma[5]; break;
            case 2: ++m.dma[6]; break;
            case 3: m.dma[7] |= 1; break;
            case 4: m.dma[7] = 0x1910; break;
            case 5: m.dma[16] |= 4; break;
            case 6: m.dma[11] = 0x1811; break;
            case 7: m.stb |= 16; break;
            case 8: m.bad_source_once = true; break;
            }
            if (!op) {
                assert(!sci2_sh4_tx_frame(&port, slot + 544));
                assert(!m.bad_source_once && m.dma_stores == stores && m.tx_starts == 1);
                tx_poisoned();
            } else {
                assert(!sci2_sh4_close(&port) && port.poisoned);
                assert(!m.bad_source_once && m.dma_stores == stores);
            }
        }
    }
}

static void tx_failures(void) {
    open_fast();
    assert(!sci2_sh4_tx_frame(&port, slot + 1) && !m.writebacks);
    tx_poisoned();
    open_fast();
    m.addr = 0x8d000000u - 512;
    assert(!sci2_sh4_tx_frame(&port, slot) && !m.writebacks);
    tx_poisoned();
    open_fast();
    m.addr = PHYS | 0xa0000000u;
    assert(!sci2_sh4_tx_frame(&port, slot) && !m.writebacks);
    tx_poisoned();
    open_fast();
    m.no_tx = true;
    assert(!sci2_sh4_tx_frame(&port, slot) && m.dma[7] == 0x1810);
    assert(!strcmp(port.arm_issue.site, "SCR.on") && port.arm_issue.value == 0);
    tx_poisoned();
    open_fast();
    assert(sci2_sh4_tx_frame(&port, slot) && sci2_sh4_tx_finish(&port) == SCI2_OK);
    unsigned before = m.dma_stores;
    m.dma[11] = 0x1811;
    assert(!sci2_sh4_tx_frame(&port, slot + 544));
    assert(!strcmp(port.arm_issue.site, "CH2"));
    assert(port.arm_issue.value == 0x1811 && m.dma_stores == before);
    tx_poisoned();
    open_fast();
    assert(sci2_sh4_tx_frame(&port, slot) && !sci2_sh4_close(&port));
    assert(m.tx_moved == 515 && !m.tx_cuts);
    tx_poisoned();

    static const char *const reason[] = {
        [2] = "clock stopped", [3] = "DMAOR changed", [5] = "buffer span",
        [6] = "port address", [7] = "CHCR1 changed", [11] = "CH2 busy",
        [13] = "CH3 busy", [14] = "SCR off", [15] = "SCR changed"
    };
    for (unsigned i = 0; i < sizeof(reason)/sizeof(reason[0]); ++i) {
        open_fast();
        assert(sci2_sh4_tx_frame(&port, slot));
        for (unsigned j = 0; j < 43; ++j) tick();
        switch (i) {
        case 0: m.stuck = true; break;
        case 1: m.no_drain = true; break;
        case 2: m.stb |= 16; break;
        case 3: m.dma[16] |= 4; break;
        case 4: m.dma[7] = 0x1813; m.sci[4] = 0x84; break; /* early TE */
        case 5: m.dma[4] = PHYS + 516; m.stuck = true; break;
        case 6: m.dma[5] = 0x55; m.stuck = true; break;
        case 7: m.dma[7] = 0x1911; break;
        case 8: m.late_error = true; break;
        case 9: m.no_duplex = true; break;
        case 10: m.bad_save = true; break;
        case 11: m.dma[11] = 0x1811; break;
        case 12: m.sci[4] |= 0x40; break;
        case 13: m.dma[15] = 0x1811; break;
        case 14: m.sci[2] = 0; break;
        case 15: m.sci[2] = 0x30; break;
        }
        assert(sci2_sh4_tx_finish(&port) == SCI2_POISONED);
        if (reason[i]) assert(!strcmp(sci2_sh4_fault(&port), reason[i]));
        if (i == 1) assert(m.tx_moved == 515 && !m.tx_guards);
        if (i == 5 || i == 6) assert(m.dma[7] == 0x1811);
        if (i == 7) assert(m.dma[7] == 0x1911);
        tx_poisoned();
    }
}

static void failures(void) {
    begin();
    m.overrun_at = 143;
    check_poison();
    assert(m.moved == 143 && !m.resets && (m.pa & 128));
    assert(!strcmp(sci2_sh4_fault(&port), "DMA short"));
    begin(); m.sci[4] |= 8; check_poison();
    begin(); m.stuck = true; check_poison();
    begin(); m.no_resume = true; check_poison();
    begin(); m.no_stop = true; check_poison();
    assert(m.pauses == 2 && m.stb == 2);
    begin(); m.bad_reset = true; check_poison();
    begin(); m.dma[16] |= 4; check_poison();
    begin(); m.dma[7] = 0x4921; check_poison();
    assert(m.dma[7] == 0x4921);
    begin(); m.dma[4] = 0x1234; check_poison();
    assert(m.dma[4] == 0x1234 && m.dma[7] == 0x4911);
    begin(); m.dma[5] = PHYS + 513; m.stuck = true; check_poison();
    assert(m.dma[7] == 0x4911);
    begin(); m.dma[7] |= 2; check_poison();
    begin(); m.dma[6] = 0; m.sci[4] |= 0x20; check_poison();
    begin(); m.stb |= 1; check_poison();
    open_fast(); m.bad_pin = true;
    assert(!bus.start(&port, slot, 512) && !sci2_sh4_close(&port));
    open_fast(); m.dma[5]++;
    assert(!bus.start(&port, slot, 512) && !m.invalidations && !sci2_sh4_close(&port));
    open_fast(); m.stuck = true;
    uint8_t rx = 17;
    assert(!bus.exchange(&port, 0xff, &rx) && rx == 17 && !sci2_sh4_close(&port));
    assert(m.pa & 128);
    /* A bulk receive stops on the first lost or overrun byte. */
    for (unsigned overrun = 0; overrun < 2; ++overrun) {
        uint8_t raw[8];
        open_fast();
        if (overrun) m.overrun_byte = 3;
        else m.stall_byte = 3;
        assert(!bus.receive(&port, raw, sizeof raw) && m.sent_count == 3);
        assert(port.poisoned && (m.pa & 128) && !strcmp(port.fault, "SCI byte"));
        assert(!bus.receive(&port, raw, 1) && m.sent_count == 3 && !sci2_sh4_close(&port));
    }
    open_fast();
    m.stb |= MSTP_SCI;
    uint8_t raw[2];
    assert(!bus.receive(&port, raw, 2) && !m.sent_count && port.poisoned);
}

int main(void) {
    leases();
    transfers();
    stream_arms();
    stream_failures();
    transmit();
    tx_failures();
    transmit_frames();
    tx_preemption();
    isolated_frames();
    isolated_failures();
    tx_polls();
    tx_poll_errors();
    frame_releases();
    frame_failures();
    frame_ownership();
    failures();
    puts("SCI2 SH-4 MMIO model passed");
    return 0;
}
