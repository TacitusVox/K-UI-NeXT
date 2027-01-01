/* SPDX-License-Identifier: GPL-3.0-only */
/* Host model for SCI3 (src/experimental/sci3/sci3.c). Host tests only, not
 * repository code, and not a console result.
 *
 * Derived from tests/sci_stream_model.h (the card, the receive-only
 * reception and the module reset are that file's). Added here, because SCI3
 * drives the registers itself where the old engine goes through its bus:
 *   - the programmed byte exchange through TDR and SSR, with the rule that a
 *     status flag may be written to 0 only after it was read as 1;
 *   - the chip-select pin through PCTRA and PDTRA;
 *   - the paced capture: channel 1 stores each byte the CPU clocks, after an
 *     arbitration delay a test can lengthen;
 *   - a lost byte at every position of a reception, the first included;
 *   - a record of the wire: chip-select edges and every byte clocked.
 * One model serves SCI3, the old stream engine and the old bus, so the
 * same card can be read by both drivers and the two wire records compared.
 * Include once, in one test file.
 *
 * MODEL_STORAGE (tests/test_sci3_cdda.c only) adds what the save worker
 * sends through a lent port: CMD10, CMD17, CMD24 and CMD13, and sectors
 * written. Without it the card is the one above, unchanged.
 *
 * MODEL_SLOW_RECEIVE (tests/test_sci3_ce.c only) admits a reception at
 * 6.25 MHz (BRR 1) and shows it in the wire record as "S515". */
#ifndef SCI3_HOST_MODEL_H
#define SCI3_HOST_MODEL_H
#include "sci_stream.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define M_SMR 0xffe00000u
#define M_BRR 0xffe00004u
#define M_SCR 0xffe00008u
#define M_TDR 0xffe0000cu
#define M_SSR 0xffe00010u
#define M_RDR 0xffe00014u
#define M_SCMR 0xffe00018u
#define M_SPTR 0xffe0001cu
#define M_STBCR 0xffc00004u
#define M_PCTRA 0xff80002cu
#define M_PDTRA 0xff800030u
#define M_SAR 0xffa00010u
#define M_DAR 0xffa00014u
#define M_TCR 0xffa00018u
#define M_CHCR 0xffa0001cu
#define M_DMAOR 0xffa00040u
#define F_TDRE 0x80u
#define F_RDRF 0x40u
#define F_ORER 0x20u
#define F_FER 0x10u
#define F_TEND 0x04u
#define AREA_BASE 0x0c100000u
#define BLOCK_BASE 0x0c200000u

static uint8_t rev8(uint8_t x) {
    uint8_t r = 0;
    for(unsigned i = 0; i < 8; ++i) if(x & (1u << i)) r |= (uint8_t)(0x80u >> i);
    return r;
}
static uint16_t model_crc16(const uint8_t *p, size_t n) {
    uint16_t crc = 0;
    for(size_t i = 0; i < n; ++i) {
        crc ^= (uint16_t)(p[i] << 8);
        for(unsigned b = 0; b < 8; ++b) crc = (uint16_t)(crc & 0x8000u ? (unsigned)(crc << 1) ^ 0x1021u : (unsigned)(crc << 1));
    }
    return crc;
}
/* A test may name one block that holds only zeros: its CRC16 is 0. */
static uint32_t model_zero_lba = UINT32_MAX;
#ifdef MODEL_STORAGE
static const uint8_t *written_at(uint32_t lba);
#endif
static uint8_t data_at(uint32_t lba, unsigned i) {
    if(lba == model_zero_lba) return 0;
#ifdef MODEL_STORAGE
    const uint8_t *sector = written_at(lba);
    if(sector) return sector[i];
#endif
    return (uint8_t)(lba * 7u + i * 13u + (i >> 8) * 3u + (lba >> 3) + 0x5a);
}

/* ---- The wire record ----
 * "v" and "^": chip select falls and rises. "ff*40": forty programmed bytes
 * with 0xff on MOSI. "R515": a receive-only reception that clocked 515 bytes
 * out of the card. */
static struct {
    char *text; size_t used, size;
    unsigned receive_run, byte_run; int last; bool on;
} wire;
static void wire_put(const char *s) {
    if(!wire.on) return;
    size_t n = strlen(s);
    if(wire.used + n + 1 > wire.size) {
        wire.size = wire.size ? wire.size * 2 : 1u << 16;
        while(wire.used + n + 1 > wire.size) wire.size *= 2;
        wire.text = realloc(wire.text, wire.size);
        assert(wire.text);
    }
    memcpy(wire.text + wire.used, s, n + 1);
    wire.used += n;
}
#ifdef MODEL_SLOW_RECEIVE
static bool wire_slow(void);
#define WIRE_RECEIVE (wire_slow() ? 'S' : 'R')
#else
#define WIRE_RECEIVE 'R'
#endif
static void wire_flush(void) {
    char line[40];
    if(wire.byte_run) {
        if(wire.byte_run == 1) snprintf(line, sizeof(line), "%02x ", (unsigned)wire.last);
        else snprintf(line, sizeof(line), "%02x*%u ", (unsigned)wire.last, wire.byte_run);
        wire.byte_run = 0;
        wire_put(line);
    }
    if(wire.receive_run) {
        snprintf(line, sizeof(line), "%c%u ", WIRE_RECEIVE, wire.receive_run);
        wire.receive_run = 0;
        wire_put(line);
    }
}
static void wire_edge(bool high) { wire_flush(); wire_put(high ? "^ " : "v "); }
static void wire_byte(uint8_t mosi) {
    if(!wire.on) return;
    if(wire.receive_run || (wire.byte_run && wire.last != mosi)) wire_flush();
    wire.last = mosi; ++wire.byte_run;
}
static void wire_receive(void) {
    if(!wire.on) return;
    if(wire.byte_run) wire_flush();
    ++wire.receive_run;
}
static void wire_reset(void) {
    wire.used = 0; wire.receive_run = 0; wire.byte_run = 0; wire.on = true;
    if(wire.text) wire.text[0] = 0;
}
static const char *wire_text(void) { wire_flush(); return wire.text ? wire.text : ""; }

/* ---- Card: SPI mode, CMD18 and CMD12, byte by byte ---- */
#ifndef MODEL_QUEUE_BYTES
#define MODEL_QUEUE_BYTES 512
#endif
static struct {
    bool streaming, start_after_queue, high_capacity;
    uint32_t lba, frame, gap, nac, nac_first, busy, blocks;
    uint8_t cmd[6], queue[MODEL_QUEUE_BYTES];
    unsigned cmd_len, qhead, qlen;
    uint32_t corrupt_lba, corrupt_count, bad_token_lba, bad_token_count;
    unsigned cmd18, cmd12, idle_cmd12, clocks;
    uint32_t idle_wait; /* bytes of 0x00 the card shows before it is idle, once */
    bool mute;          /* the card answers nothing: 0xff to every command */
    uint8_t last_cmd[6];
    uint8_t cmd12_r1;   /* CMD12's answer (0: accepted) */
#ifdef MODEL_STORAGE
    bool single;        /* CMD17: the stream ends after one block */
    unsigned wstate, wcount, cmd10, cmd17, cmd24, cmd13;
    uint32_t wlba;
    uint8_t wbuf[514];
    struct { bool used; uint32_t lba; uint8_t data[512]; } written[4];
#endif
} card;
#ifdef MODEL_STORAGE
static const uint8_t *written_at(uint32_t lba) {
    for(unsigned i = 0; i < 4u; ++i) if(card.written[i].used && card.written[i].lba == lba) return card.written[i].data;
    return NULL;
}
#endif
static void enqueue(uint8_t value) { assert(card.qlen < sizeof(card.queue)); card.queue[(card.qhead + card.qlen++) % sizeof(card.queue)] = value; }
static uint8_t stream_byte(void) {
    uint32_t f = card.frame++;
    uint8_t value;
    if(f < card.gap) value = 0xff;
    else if(f == card.gap) {
        value = 0xfe;
        if(card.bad_token_count && card.lba == card.bad_token_lba) {--card.bad_token_count; value = 0xfc;}
    } else if(f <= card.gap + 512u) {
        value = data_at(card.lba, f - card.gap - 1u);
        if(card.corrupt_count && card.lba == card.corrupt_lba && f - card.gap - 1u == 77u) value ^= 0x10u;
    } else {
        uint8_t block[512];
        for(unsigned i = 0; i < 512; ++i) block[i] = data_at(card.lba, i);
        uint16_t crc = model_crc16(block, 512);
        value = f == card.gap + 513u ? (uint8_t)(crc >> 8) : (uint8_t)crc;
        if(f == card.gap + 514u) {
            if(card.corrupt_count && card.lba == card.corrupt_lba) --card.corrupt_count;
            ++card.lba; card.frame = 0; card.gap = card.nac;
#ifdef MODEL_STORAGE
            if(card.single) {card.single = false; card.streaming = false;}
#endif
        }
    }
    return value;
}
static void card_command(void) {
    uint8_t index = card.cmd[0] & 0x3fu;
    uint32_t argument = (uint32_t)card.cmd[1] << 24 | (uint32_t)card.cmd[2] << 16 |
        (uint32_t)card.cmd[3] << 8 | card.cmd[4];
    memcpy(card.last_cmd, card.cmd, 6);
    if(card.mute) return;
    if(index == 12) {
        ++card.cmd12;
        if(!card.streaming && !card.start_after_queue) {
            ++card.idle_cmd12;
            enqueue(0xff); enqueue(0x04);
            return;
        }
        card.streaming = card.start_after_queue = false;
        card.qlen = 0;
        enqueue(0x3c); /* stuff byte: whatever was on the line */
        enqueue(card.cmd12_r1);
        for(uint32_t i = 0; i < card.busy; ++i) enqueue(0x00);
        return;
    }
    if(index == 18) {
        ++card.cmd18;
        assert(!card.streaming);
        uint32_t lba = card.high_capacity ? argument : argument >> 9;
        assert(card.high_capacity || !(argument & 511u));
        enqueue(0xff);
        if(lba >= card.blocks) {enqueue(0x40); return;}
        enqueue(0x00);
        card.lba = lba; card.frame = 0; card.gap = card.nac_first;
        card.start_after_queue = true;
        return;
    }
#ifdef MODEL_STORAGE
    uint32_t lba = card.high_capacity ? argument : argument >> 9;
    if(index == 17) {
        ++card.cmd17;
        assert(!card.streaming && !card.start_after_queue);
        enqueue(0xff);
        if(lba >= card.blocks) {enqueue(0x40); return;}
        enqueue(0x00);
        card.lba = lba; card.frame = 0; card.gap = card.nac_first;
        card.start_after_queue = true; card.single = true;
        return;
    }
    if(index == 10) {
        ++card.cmd10;
        uint8_t cid[16];
        for(unsigned i = 0; i < 16u; ++i) cid[i] = (uint8_t)(0x10u + i * 5u);
        uint16_t crc = model_crc16(cid, 16);
        enqueue(0xff); enqueue(0x00); enqueue(0xff); enqueue(0xfe);
        for(unsigned i = 0; i < 16u; ++i) enqueue(cid[i]);
        enqueue((uint8_t)(crc >> 8)); enqueue((uint8_t)crc);
        return;
    }
    if(index == 24) {
        ++card.cmd24;
        enqueue(0xff);
        if(lba >= card.blocks) {enqueue(0x40); return;}
        enqueue(0x00);
        card.wstate = 1; card.wcount = 0; card.wlba = lba;
        return;
    }
    if(index == 13) {
        ++card.cmd13;
        enqueue(0xff); enqueue(0x00); enqueue(0x00);
        return;
    }
#endif
    assert(!"unexpected command");
}
#ifdef MODEL_STORAGE
/* A CMD24's data block, byte by byte from MOSI: the start token, 512 bytes,
 * the CRC; then the data response and eight busy bytes. */
static void card_write(uint8_t mosi) {
    if(card.wstate == 1) {
        if(mosi == 0xfeu) {card.wstate = 2; card.wcount = 0;}
        return;
    }
    card.wbuf[card.wcount++] = mosi;
    if(card.wcount < sizeof(card.wbuf)) return;
    card.wstate = 0;
    uint16_t crc = model_crc16(card.wbuf, 512);
    if(crc != (uint16_t)(card.wbuf[512] << 8 | card.wbuf[513])) {enqueue(0xeb); return;}
    unsigned slot = 0;
    while(slot < 4u && card.written[slot].used && card.written[slot].lba != card.wlba) ++slot;
    assert(slot < 4u);
    card.written[slot].used = true; card.written[slot].lba = card.wlba;
    memcpy(card.written[slot].data, card.wbuf, 512);
    enqueue(0xe5);
    for(unsigned i = 0; i < 8u; ++i) enqueue(0x00);
}
#endif
static uint8_t card_clock(uint8_t mosi) {
    uint8_t out;
    ++card.clocks;
    if(card.qlen) {out = card.queue[card.qhead]; card.qhead = (card.qhead + 1u) % sizeof(card.queue); --card.qlen;}
    else if(card.start_after_queue) {card.start_after_queue = false; card.streaming = true; out = stream_byte();}
    else if(card.streaming) out = stream_byte();
    else if(card.idle_wait) {--card.idle_wait; out = 0x00;}
    else out = 0xff;
#ifdef MODEL_STORAGE
    if(card.wstate) {card_write(mosi); return out;}
#endif
    if(card.cmd_len || (mosi & 0xc0u) == 0x40u) {
        card.cmd[card.cmd_len++] = mosi;
        if(card.cmd_len == 6) {card.cmd_len = 0; card_command();}
    }
    return out;
}

/* ---- SCI, port pin and DMA channel 1 ---- */
static struct {
    uint8_t smr, brr, scr, tdr, tsr, ssr, rdr, scmr, sptr, stbcr;
    uint8_t seen;        /* status flags read as 1 since each was last set */
    uint32_t pctra; bool latch; /* PA7 mode bits and its output latch */
    bool rx;             /* a receive-only reception is running */
    bool shifting;       /* a programmed byte is on the wire */
    bool queued;         /* TDR holds the next byte while one is on the wire */
    /* A programmed byte starts only when the one before it has wholly ended.
     * The unpaced capture (the Standard reader without the virtual VMU, old
     * and new) puts the next byte behind the one on the wire, which the SCI
     * allows; its runs set this, and only a capture may do it. With it set
     * the channel's delay in storing a byte is counted in status reads, the
     * only register an unpaced capture polls. */
    bool allow_queue;
    bool sptr_touched;   /* SPTR was read or written since the model's reset */
    bool taking;         /* the channel has a request for the byte in RDR */
    unsigned byte_left, take_left;
    uint32_t sar, dar, tcr, chcr, dmaor;
    /* Tunables. byte_delay: status reads before a programmed byte completes.
     * arb_delay: count reads before the channel stores a paced byte.
     * hold_at/hold_for: the paced byte with this index waits that many more
     * count reads (the bus held by another channel); hold_for ~0u: for ever. */
    unsigned byte_delay, arb_delay, hold_at, hold_for;
    bool hold_armed;
    unsigned rx_delay, delay;
    /* A reception loses a byte when the channel has stored loss_at bytes and
     * is then held off the bus: the next byte waits in RDR and the one after
     * it overruns. late_take: back on the bus, the channel stores the byte
     * RDR held (as the console does). in_flight: that store reads RDR but
     * lands only at a fence after the channel is stopped. */
    bool loss_armed, late_take, in_flight, flying;
    unsigned loss_at;
    uint8_t flight;
    bool stall, foreign_during_rx;
    /* error_at: 1 + the index of the programmed byte (counted from the last
     * reset of the count) whose completion raises a framing error. */
    unsigned programmed, error_at;
    /* The model refuses writes and reads a test did not expect. */
    bool sptr_stuck;     /* SPTR ignores writes (a pin another owner drives) */
    bool reset_dead;     /* the module's registers do not reset in standby */
    bool wake_dead;      /* MSTP0 stays set whatever is written */
    bool stuck_brr;      /* BRR ignores writes */
    /* SCI3 never reads or writes an SCI register of a stopped module. The
     * old bus reads five of them before it wakes one, so its runs relax
     * this, and so does a test of a module that will not wake or restart.
     * Relaxed, a stopped module reads its reset values and ignores writes. */
    bool lax_standby;
    /* The block capture borrows the channel with interrupts masked. */
    unsigned masked, masks;
    uint8_t *areas[2];
    /* One more destination: a caller's block buffer, at the console address
     * the test gives it (P1 0x8c......, P2 0xac......, or anything else). */
    uint8_t *extra; uint32_t extra_addr, extra_bytes;
    unsigned purges, module_resets, dma_starts, paced_starts, settles, fences, wakes;
    /* Whether a flag read as 1 before the transmitter was stopped still
     * counts as read once it runs again is not on record for the console.
     * A run that sets this takes the careful side: turning the transmitter
     * on forgets that TDRE and TEND were read. */
    bool strict_witness;
    /* SCSCMR1.SDIR (bit 3): the receiver asked for bytes most significant
     * bit first, as the card sends them. The owner's console honours the
     * request in clocked synchronous mode (docs/toy-wire-stream-test-74.md,
     * finding 3); sdir_ignored models a console that does not. sdir_bytes
     * counts the bytes received with the request standing, sdir_asks the
     * times it was made. */
#ifdef MODEL_SLOW_RECEIVE
    uint8_t rx_brr;      /* the clock divisor of the last reception armed */
    /* The music's runs (tests/test_wince_music_runs.c): rx_step, the most
     * bytes one look at the port lets a reception take (0: all of it);
     * rx_total, the length loss_at counts from (0: a block's 513). */
    uint32_t rx_step, rx_total;
#endif
    bool sdir_ignored;
    unsigned sdir_bytes, sdir_asks, order_wait;
} m;
#ifdef MODEL_SLOW_RECEIVE
static bool wire_slow(void) { return m.rx_brr != 0; }
#endif
static bool as_sent(void) { return (m.scmr & 8u) && !m.sdir_ignored; }
static bool cs_high(void) { return (m.pctra & 0xc000u) != 0x4000u || m.latch; }
static uint8_t *memory(uint32_t address) {
    for(unsigned i = 0; i < 2; ++i) {
        uint32_t base = AREA_BASE + i * 0x1000u;
        if(m.areas[i] && address >= base && address < base + KUI_SCI_STREAM_AREA_BYTES) return m.areas[i] + (address - base);
    }
    if(m.extra && address >= (m.extra_addr & 0x1fffffffu) &&
       address - (m.extra_addr & 0x1fffffffu) < m.extra_bytes)
        return m.extra + (address - (m.extra_addr & 0x1fffffffu));
    assert(!"DMA outside the receive buffers");
    return NULL;
}
static void raise(uint8_t flag) { m.ssr |= flag; m.seen &= (uint8_t)~flag; }
static bool channel_on(void) {
    return (m.chcr & 1u) && m.tcr && m.sar == (M_RDR & 0x1fffffffu) && (m.dmaor & 7u) == 1u;
}
/* A whole receive-only reception: the receiver clocks the card until it
 * overruns. */
static void receive(void) {
    if(m.stall) return;
#ifdef MODEL_SLOW_RECEIVE
    uint32_t left = m.rx_step ? m.rx_step : ~0u;
    const uint32_t whole = m.rx_total ? m.rx_total : 513u;
#else
    const uint32_t whole = 513u;
#endif
    m.rx = false;
    if(m.foreign_during_rx) {m.sar = 0x0c300000u; m.foreign_during_rx = false;}
    for(;;) {
#ifdef MODEL_SLOW_RECEIVE
        if(!left--) {m.rx = true; return;}
#endif
        const uint8_t sent = card_clock(0xff);
        const uint8_t byte = as_sent() ? sent : rev8(sent);
        if(m.scmr & 8u) ++m.sdir_bytes;
        wire_receive();
        bool held = m.loss_armed && whole - m.tcr == m.loss_at;
        if(channel_on() && !held) {
            *memory(m.dar++) = byte;
            if(!--m.tcr) m.chcr |= 2u;
        } else if(!(m.ssr & F_RDRF)) {
            m.rdr = byte; raise(F_RDRF);
        } else {
            raise(F_ORER);
            m.loss_armed = false;
            if(m.late_take && channel_on()) {
                if(m.in_flight) {m.flight = m.rdr; m.flying = true; m.in_flight = false;}
                else {
                    *memory(m.dar++) = m.rdr;
                    if(!--m.tcr) m.chcr |= 2u;
                }
                m.ssr &= (uint8_t)~F_RDRF;
            }
            return;
        }
    }
}
static void land(void) {
    if(!m.flying) return;
    m.flying = false;
    *memory(m.dar++) = m.flight;
    if(!--m.tcr) m.chcr |= 2u;
}
/* The channel stores the paced byte waiting in RDR. */
static void channel_take(void) {
    m.taking = false;
    if(!channel_on()) return;
    *memory(m.dar++) = m.rdr;
    m.ssr &= (uint8_t)~F_RDRF;
    if(!--m.tcr) m.chcr |= 2u;
}
/* A programmed byte reaches its last bit. */
static void complete(void) {
    m.shifting = false;
    /* With the request standing only 0xff may be sent: it is the same byte
     * in either order, whatever the console does with the request. */
    assert(!(m.scmr & 8u) || m.tsr == 0xffu);
    const uint8_t mosi = rev8(m.tsr);
    wire_byte(mosi);
    if((m.scmr & 8u) && (m.scr & 0x10u)) ++m.sdir_bytes;
    const uint8_t miso = cs_high() ? 0xffu : card_clock(mosi);
    ++m.programmed;
    if(m.error_at && m.programmed == m.error_at) {m.error_at = 0; raise(F_FER);}
    if(m.scr & 0x10u) {
        if(m.ssr & F_RDRF) raise(F_ORER);
        else {
            m.rdr = as_sent() ? miso : rev8(miso); raise(F_RDRF);
            if(m.scr == 0x70u && channel_on()) {
                m.taking = true;
                m.take_left = m.arb_delay;
                if(m.hold_armed && 512u - m.tcr == m.hold_at) {
                    m.hold_armed = false;
                    m.take_left = m.hold_for == ~0u ? ~0u : m.take_left + m.hold_for;
                }
                if(!m.take_left) channel_take();
            }
        }
    }
    if(m.queued) {
        /* The waiting byte moves into the shift register at once. */
        m.queued = false;
        m.tsr = m.tdr; m.shifting = true; m.byte_left = m.byte_delay;
        raise(F_TDRE);
    } else if(m.ssr & F_TDRE) m.ssr |= F_TEND;
}
static void status_tick(void) {
    if(m.rx) {
        if(m.rx_delay) --m.rx_delay;
        else receive();
    }
    if(m.shifting) {
        if(m.byte_left) --m.byte_left;
        else complete();
    }
}
static void count_tick(void) {
    if(m.taking && m.take_left != ~0u) {
        if(m.take_left) --m.take_left;
        if(!m.take_left) channel_take();
    }
}
static void module_reset(void) {
    if(m.reset_dead) return;
    m.scr = 0; m.smr = 0; m.brr = 0xff; m.scmr = 0; m.ssr = 0x84; m.seen = 0; m.rdr = 0;
    m.rx = false; m.shifting = false; m.taking = false;
    ++m.module_resets;
}
#ifdef OLD_DRIVER
#define MODEL_CLAIM_LOOK 0 /* the delivered driver runs with lax_standby set */
#else
bool sci3_host_held(void);
#define MODEL_CLAIM_LOOK (!sci3_host_held())
#endif
static uint32_t model_read(uint32_t address, unsigned width) {
    /* A stopped module is read only by the claim's look at its settings, before
     * it has taken the port, as the delivered claim does. Once the port is
     * held, a stopped module is never read. */
    if(address >= M_SMR && address <= M_SPTR)
        assert(m.lax_standby || !(m.stbcr & 1u) ||
            (MODEL_CLAIM_LOOK && address != M_TDR && address != M_RDR && address != M_SPTR));
    switch(address) {
    case M_SMR: assert(width == 1); return m.smr;
    case M_BRR: assert(width == 1); return m.brr;
    case M_SCR: assert(width == 1); return m.scr;
    case M_SSR:
        assert(width == 1);
        status_tick();
        if(m.allow_queue) count_tick();
        m.seen |= m.ssr & 0xf8u;
        return m.ssr;
    case M_RDR: assert(width == 1); return m.rdr;
    case M_SCMR: assert(width == 1); return m.scmr;
    case M_SPTR: assert(width == 1); m.sptr_touched = true; return m.sptr;
    case M_STBCR: assert(width == 1); return m.stbcr;
    case M_PCTRA: assert(width == 4); return m.pctra;
    case M_PDTRA: assert(width == 2); return cs_high() ? 0x80u : 0;
    case M_SAR: assert(width == 4); return m.sar;
    case M_DAR: assert(width == 4); status_tick(); return m.dar;
    case M_TCR: assert(width == 4); status_tick(); count_tick(); return m.tcr;
    case M_CHCR: assert(width == 4); status_tick(); count_tick(); return m.chcr;
    case M_DMAOR: assert(width == 4); return m.dmaor;
    default: assert(!"unexpected read"); return 0;
    }
}
static void model_write(uint32_t address, uint32_t value, unsigned width) {
    if(address >= M_SMR && address <= M_SPTR && (m.stbcr & 1u)) {
        assert(m.lax_standby); /* nor written */
        if(address != M_SPTR) return; /* the pin register is not the module's */
    }
    /* A changed bit order is followed by at least one bit interval before
     * the port is started (the manual's order for a change of format): a
     * settle, or five register writes as in Toy Commander Test 74. */
    if(address == M_SCR && (value & 0x30u) && !(m.scr & 0x30u)) assert(!m.order_wait);
    if(m.order_wait && address != M_SCMR) --m.order_wait;
    switch(address) {
    case M_SMR: assert(width == 1); m.smr = (uint8_t)value; break;
    case M_BRR: assert(width == 1); if(!m.stuck_brr) m.brr = (uint8_t)value; break;
    case M_SCR:
        assert(width == 1);
        /* The receiver and transmitter change only between whole bytes. */
        assert(!m.shifting || (uint8_t)value == m.scr || !value);
        if(m.strict_witness && !(m.scr & 0x20u) && (value & 0x20u)) m.seen &= (uint8_t)~(F_TDRE | F_TEND);
        m.scr = (uint8_t)value;
        if(!(value & 0x20u)) {m.ssr |= F_TDRE | F_TEND; m.shifting = false; m.queued = false;}
        if(!(value & 0x10u)) {m.rx = false; m.taking = false;}
        else if(value == 0x50u) {
            /* Receive only: TxD is a pin held high, the card is selected. */
            assert(m.sptr == 0x83u && !cs_high() && !m.flying);
#ifdef MODEL_SLOW_RECEIVE
            assert(m.brr <= 1u && m.smr == 0x80u);
            m.rx_brr = m.brr;
#else
            assert(m.brr == 0 && m.smr == 0x80u);
#endif
            m.rx = true; m.rx_delay = m.delay; ++m.dma_starts;
        } else if(value == 0x70u) {
            assert(!cs_high() && m.brr == 0 && m.smr == 0x80u);
            assert(m.masked); /* a capture runs with interrupts masked */
            ++m.paced_starts;
        }
        break;
    case M_TDR: assert(width == 1); m.tdr = (uint8_t)value; break;
    case M_SSR: {
        assert(width == 1);
        uint8_t cleared = (uint8_t)(m.ssr & ~value & 0xf8u);
        /* A flag is cleared only by writing 0 after it was read as 1. */
        assert(!(cleared & ~m.seen));
        m.ssr = (uint8_t)((m.ssr & 0x07u) | (m.ssr & value & 0xf8u));
        m.seen &= (uint8_t)~cleared;
        if((cleared & F_TDRE) && (m.scr & 0x20u)) {
            assert(!m.rx && m.smr == 0x80u && m.brr == 0 && (m.scr & 0x10u));
            if(m.shifting) {
                /* TDR stays full behind the byte on the wire. */
                assert(m.allow_queue && !m.queued && m.scr == 0x70u);
                m.queued = true;
            } else {
                /* TDR moves to the shift register: one byte goes on the wire. */
                m.tsr = m.tdr; m.shifting = true; m.byte_left = m.byte_delay;
                m.ssr &= (uint8_t)~F_TEND;
                raise(F_TDRE);
            }
        }
        break;
    }
    case M_SCMR:
        assert(width == 1);
        /* The bit order is changed only with the port stopped. */
        assert(!((m.scmr ^ value) & 8u) || !m.scr);
        if((value & 8u) && !(m.scmr & 8u)) ++m.sdir_asks;
        if((m.scmr ^ value) & 8u) m.order_wait = 5;
        m.scmr = (uint8_t)value;
        break;
    case M_SPTR: assert(width == 1); m.sptr_touched = true; if(!m.sptr_stuck) m.sptr = (uint8_t)value; break;
    case M_STBCR:
        assert(width == 1);
        if((value & 1u) && !(m.stbcr & 1u)) module_reset();
        if(!(value & 1u) && (m.stbcr & 1u)) {
            if(m.wake_dead) value |= 1u;
            else ++m.wakes;
        }
        m.stbcr = (uint8_t)value;
        break;
    case M_PCTRA: {
        assert(width == 4);
        bool before = cs_high();
        m.pctra = value;
        if(cs_high() != before) {wire_edge(cs_high()); if(cs_high()) card.cmd_len = 0;}
        break;
    }
    case M_PDTRA: {
        assert(width == 2);
        bool before = cs_high();
        m.latch = (value & 0x80u) != 0;
        if(cs_high() != before) {
            assert(!m.shifting && !m.rx); /* only between whole bytes */
            wire_edge(cs_high());
            if(cs_high()) card.cmd_len = 0;
        }
        break;
    }
    case M_SAR: assert(width == 4); land(); m.sar = value; break;
    case M_DAR: assert(width == 4); land(); m.dar = value; break;
    case M_TCR: assert(width == 4); land(); m.tcr = value; break;
    case M_CHCR: assert(width == 4); m.chcr = (value & ~2u) | (m.chcr & value & 2u); break;
    default: assert(!"unexpected write");
    }
}
static void model_fence(void) {
    ++m.fences;
    if(!(m.chcr & 1u)) land(); /* only once the channel is stopped */
}
static uint32_t model_physical(const void *buffer) {
    for(unsigned i = 0; i < 2; ++i) if(m.areas[i] && buffer == m.areas[i]) return AREA_BASE + i * 0x1000u;
    return 0;
}
/* The console address of a caller's buffer; 0 for one the test did not place. */
static uint32_t model_address(const void *buffer) {
    for(unsigned i = 0; i < 2; ++i) if(m.areas[i] && buffer == m.areas[i]) return 0x80000000u | (AREA_BASE + i * 0x1000u);
    if(m.extra && buffer == m.extra) return m.extra_addr;
    return 0;
}
static void model_reset(void) {
    model_zero_lba = UINT32_MAX;
    memset(&card, 0, sizeof(card));
    card.nac = 1; card.nac_first = 40; card.busy = 6; card.blocks = 100000; card.high_capacity = true;
    memset(&m, 0, sizeof(m));
    /* As a game leaves the port: the module stopped, PA7 an input pulled up. */
    m.smr = 0; m.brr = 0xff; m.scr = 0; m.ssr = 0x84u; m.sptr = 0; m.stbcr = 0x03u;
    m.pctra = 0x000a03f0u; m.latch = false;
    m.sar = 0x11111111u; m.dar = 0x22222222u; m.tcr = 0x33u; m.chcr = 0; m.dmaor = 0x8201u;
    m.late_take = true; /* as on the console */
    m.byte_delay = 2;
    wire_reset();
}

/* ---- The three sets of hooks: SCI3, the old stream engine, the old bus ---- */
uint32_t sci3_host_read(uint32_t address, unsigned width);
void sci3_host_write(uint32_t address, uint32_t value, unsigned width);
void sci3_host_settle(unsigned count);
void sci3_host_fence(void);
uint32_t sci3_host_physical(const void *buffer);
uint32_t sci3_host_address(const void *buffer);
void sci3_host_purge(const void *buffer, unsigned bytes);
uint32_t sci3_host_mask(void);
void sci3_host_unmask(uint32_t before);
uint32_t kui_sci_stream_test_read(uint32_t address, unsigned width);
void kui_sci_stream_test_write(uint32_t address, uint32_t value, unsigned width);
void kui_sci_stream_test_settle(unsigned count);
uint32_t kui_sci_stream_test_physical(const void *area);
void kui_sci_stream_test_purge(const void *area, unsigned bytes);
void kui_sci_stream_test_fence(void);
uint32_t kui_sci_sd_test_read(uint32_t address, unsigned width);
void kui_sci_sd_test_write(uint32_t address, uint32_t value, unsigned width);
void kui_sci_sd_test_delay(uint32_t count);
uint32_t kui_sci_sd_test_irq_disable(void);
void kui_sci_sd_test_irq_restore(uint32_t value);
uint32_t kui_sci_sd_test_dma_address(const void *buffer, size_t count);
void kui_sci_sd_test_cache_purge(void *buffer, size_t count);

uint32_t sci3_host_read(uint32_t address, unsigned width) { return model_read(address, width); }
void sci3_host_write(uint32_t address, uint32_t value, unsigned width) { model_write(address, value, width); }
void sci3_host_settle(unsigned count) { (void)count; ++m.settles; m.order_wait = 0; }
void sci3_host_fence(void) { model_fence(); }
uint32_t sci3_host_physical(const void *buffer) { return model_physical(buffer); }
uint32_t sci3_host_address(const void *buffer) { return model_address(buffer); }
void sci3_host_purge(const void *buffer, unsigned bytes) {
    (void)buffer;
    assert(bytes == KUI_SCI_STREAM_AREA_BYTES || bytes == 512u);
    ++m.purges;
}
uint32_t kui_sci_stream_test_read(uint32_t address, unsigned width) { return model_read(address, width); }
void kui_sci_stream_test_write(uint32_t address, uint32_t value, unsigned width) { model_write(address, value, width); }
void kui_sci_stream_test_settle(unsigned count) { (void)count; ++m.settles; m.order_wait = 0; }
uint32_t kui_sci_stream_test_physical(const void *area) {
    uint32_t address = model_physical(area);
    assert(address);
    return address;
}
void kui_sci_stream_test_purge(const void *area, unsigned bytes) {
    assert(bytes == KUI_SCI_STREAM_AREA_BYTES && !((uintptr_t)area & 31u));
    ++m.purges;
}
void kui_sci_stream_test_fence(void) { model_fence(); }
uint32_t kui_sci_sd_test_read(uint32_t address, unsigned width) { return model_read(address, width); }
void kui_sci_sd_test_write(uint32_t address, uint32_t value, unsigned width) { model_write(address, value, width); }
void kui_sci_sd_test_delay(uint32_t count) { (void)count; ++m.settles; m.order_wait = 0; }
/* Both drivers' captures mask interrupts through these: the value handed
 * back must be the one given out, and the mask is never left set. */
static uint32_t model_mask(void) { ++m.masks; return 0x600000f0u + m.masked++; }
static void model_unmask(uint32_t before) { assert(m.masked && before == 0x600000f0u + m.masked - 1u); --m.masked; }
uint32_t sci3_host_mask(void) { return model_mask(); }
void sci3_host_unmask(uint32_t before) { model_unmask(before); }
uint32_t kui_sci_sd_test_irq_disable(void) { return model_mask(); }
void kui_sci_sd_test_irq_restore(uint32_t value) { model_unmask(value); }
/* The delivered bus tests its buffer's address only in the console build
 * (dma_address in sci_sd_bus.c); this hook applies that same rule to the
 * address the test gave the buffer. */
uint32_t kui_sci_sd_test_dma_address(const void *buffer, size_t count) {
    assert(count == 512u);
    uint32_t p = model_address(buffer);
    if((p & 31u) || ((p >> 24) != 0x8cu && (p >> 24) != 0xacu)) return 0;
    p &= 0x1fffffffu;
    return p <= 0x0d000000u - 512u ? p : 0;
}
void kui_sci_sd_test_cache_purge(void *buffer, size_t count) {
    (void)buffer;
    assert(count == 512u);
    ++m.purges;
}
#endif
