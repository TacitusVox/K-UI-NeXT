/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by Michael Goers (TacitusVox)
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
static void writeback_sector(const uint8_t *);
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
    uint16_t pa, iprb, gpio;
    uint32_t dma[17], pctra, addr;
    unsigned stores, polls, invalidations, pauses, resets, sent_count;
    unsigned overrun_at, moved, pending;
    unsigned writebacks, tx_starts, tx_guards, tx_drain, tx_cuts, tx_moved;
    bool no_tx, no_duplex, no_drain, late_error, bad_save;
    bool blocked, stuck, no_resume, no_stop, bad_reset, bad_pin, read_rdr, drop_tail;
    uint8_t ram[CAP], sent_sector[512];
} m;

static uint32_t block_irqs(void) {
    assert(!m.blocked);
    m.blocked = true;
    return 0x40000000;
}

static void unblock_irqs(uint32_t sr) {
    assert(m.blocked && sr == 0x40000000);
    m.blocked = false;
}

static uint32_t p1_address(const uint8_t *p) {
    assert(p == slot || p == slot + 1 || p == slot + 512);
    return m.addr + (uint32_t)(p - slot);
}

static void invalidate(uint8_t *p, uint32_t n) {
    assert(!m.blocked && p == slot && n <= CAP && !(n & 31));
    ++m.invalidations;
    memcpy(p, m.ram, n);
}

static void writeback_sector(const uint8_t *p) {
    assert(!m.blocked && (p == slot || p == slot + 512));
    ++m.writebacks;
    memcpy(m.ram + (p - slot), p, 512);
}

static void tx_guard(void) {
    assert(!m.blocked && m.sci[2] == 0xa0 && m.sci[4] == 0x84);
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
    }
    if (m.sci[2] == 0xa0) {
        /* DMA finishes with one byte queued and another still shifting.
         * TDRE and TEND must rise separately, both later than TE. */
        if (m.tx_drain && !m.no_drain)
            m.sci[4] |= --m.tx_drain ? 0x80 : 0x04;
        if (m.dma[7] != 0x1811 || !m.dma[6] || m.dma[16] != 0x8201) return;
        assert(m.dma[4] >= PHYS && m.dma[4] - PHYS < CAP && m.tx_moved < 512);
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
    if (a == 0xffc00004u) return m.stb;
    assert(!(m.stb & 1) && a >= 0xffe00000u && a <= 0xffe0001cu && !(a & 3));
    if (a == 0xffe00010u) {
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
        m.sci[4] &= (uint8_t)~clear;
        if (clear & 128) {
            assert(m.sci[2] == 0x30 && !m.pending);
            ++m.sent_count;
            m.sent = m.sci[3];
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
        assert(m.sci[4] == 0x84 && !m.sci[7] && m.writebacks == m.tx_starts + 1);
        assert(m.dma[7] == 0x1811 && m.dma[6] == 512);
        assert(m.dma[5] == 0x1fe0000c && (m.dma[4] == PHYS || m.dma[4] == PHYS + 512));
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
    if (a == 0xff80002cu) return m.pctra;
    assert(!(m.stb & 16) && a >= 0xffa00000u && a <= 0xffa00040u && !(a & 3));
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
        uint8_t *sector = slot + (j % 2) * 512;
        for (unsigned i = 0; i < 512; ++i)
            sector[i] = (uint8_t)(i * 11 + j);
        uint8_t answer;
        assert(bus.exchange(&port, 0xfc, &answer));
        assert(sci2_sh4_tx_start(&port, sector));
        assert(port.active && !m.blocked && !m.tx_moved);
        assert(!bus.select(&port, false) && !bus.fast(&port, false));
        assert(!bus.exchange(&port, 0, &answer) && !bus.start(&port, slot, 512));
        assert(!sci2_sh4_tx_start(&port, sector) && bus.finish(&port) == SCI2_POISONED);
        /* Exercise finishing before, at and after the last DMA request. */
        for (unsigned i = 0; i < j * 512; ++i) tick();
        if (j == 1) assert(m.dma[7] == 0x1813 && m.tx_drain == 2 && !m.sci[4]);
        assert(sci2_sh4_tx_finish(&port) == SCI2_OK);
        assert(m.tx_moved == 512 && !memcmp(sector, m.sent_sector, 512));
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
    unsigned stores = m.stores;
    assert(!bus.select(&port, true) && !bus.start(&port, slot, 512));
    assert(!sci2_sh4_tx_start(&port, slot) && !sci2_sh4_close(&port));
    assert(!sci2_sh4_open(&port, &bus) && m.stores == stores);
    assert(!m.resets && !m.invalidations);
}

static void tx_failures(void) {
    open_fast();
    assert(!sci2_sh4_tx_start(&port, slot + 1) && !m.writebacks);
    tx_poisoned();
    open_fast();
    m.addr = 0x8d000000u - 480;
    assert(!sci2_sh4_tx_start(&port, slot) && !m.writebacks);
    tx_poisoned();
    open_fast();
    m.addr = PHYS | 0xa0000000u;
    assert(!sci2_sh4_tx_start(&port, slot) && !m.writebacks);
    tx_poisoned();
    open_fast();
    m.no_tx = true;
    assert(!sci2_sh4_tx_start(&port, slot) && m.dma[7] == 0x1810);
    tx_poisoned();
    open_fast();
    assert(sci2_sh4_tx_start(&port, slot) && !sci2_sh4_close(&port));
    assert(m.tx_moved == 512 && !m.tx_cuts);
    tx_poisoned();

    for (unsigned i = 0; i < 13; ++i) {
        open_fast();
        assert(sci2_sh4_tx_start(&port, slot));
        for (unsigned j = 0; j < 43; ++j) tick();
        switch (i) {
        case 0: m.stuck = true; break;
        case 1: m.no_drain = true; break;
        case 2: m.stb |= 16; break;
        case 3: m.dma[16] |= 4; break;
        case 4: m.dma[7] = 0x1813; m.sci[4] = 0x84; break; /* early TE */
        case 5: m.dma[4] = PHYS + 513; m.stuck = true; break;
        case 6: m.dma[5] = 0x55; m.stuck = true; break;
        case 7: m.dma[7] = 0x1911; break;
        case 8: m.late_error = true; break;
        case 9: m.no_duplex = true; break;
        case 10: m.bad_save = true; break;
        case 11: m.dma[11] = 0x1811; break;
        case 12: m.sci[4] |= 0x40; break;
        }
        assert(sci2_sh4_tx_finish(&port) == SCI2_POISONED);
        if (i == 1) assert(m.tx_moved == 512 && !m.tx_guards);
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
}

int main(void) {
    leases();
    transfers();
    stream_arms();
    stream_failures();
    transmit();
    tx_failures();
    failures();
    puts("SCI2 SH-4 MMIO model passed");
    return 0;
}
