/* SPDX-License-Identifier: GPL-3.0-only */
/* The stand-alone reader's demand proof on SCI3 (docs/sci3-spec.md 13.1 and
 * 15.5): tests/test_retail_async_standalone.c and the scheduler as they are,
 * with src/experimental/sci3/sci3.c in place of sci_stream.c.
 * tests/run_sci3_demand.py puts this file in front of the test file.
 *
 * The test's card, SCI and DMA model is tests/sci_stream_model.h, unchanged:
 * the same card, the same receive-only reception, the same lost bytes, the
 * same module reset. The old engine clocks its programmed bytes and moves the
 * chip select through two bus callbacks; SCI3 does both through registers.
 * This file adds those registers to the same model:
 *   - TDR and the programmed byte that clearing TDRE starts, with the checks
 *     the model's bus callback makes (fast setting, no reception running);
 *   - PDTRA's chip-select bit, with the callback's check on deselect;
 *   - PCTRA, the pin's mode.
 * A latched bus fault (m.healthy false) shows as a framing error on the next
 * programmed byte, which is how SCI3 latches one; the old model's own answer
 * (kui_sci_sd_healthy reading m.healthy) is not linked, SCI3's is.
 *
 * The claim is the test's own, as for the old engine: it counts claims,
 * refuses when hw.busy_bus is set, and marks the port claimed in the fast
 * setting the fixture sets up. SCI3's claim is checked by its own host
 * checks (tests/test_sci3_stream.c), not here. */
#ifndef SCI3_DEMAND_MODEL_H
#define SCI3_DEMAND_MODEL_H
#include "sci_stream_model.h"

#define TWIN_TDR 0xffe0000cu
#define TWIN_PCTRA 0xff80002cu

static uint8_t twin_tdr;
static uint32_t twin_pctra = 0x4000u; /* PA7 an output, as the fixture's port */
static unsigned twin_bytes;

/* A programmed byte: TDRE cleared with the transmitter on. */
static void twin_byte(void) {
    assert(!(m.stbcr & 1u) && m.brr == 0 && m.smr == 0x80u && !m.rx);
    if(m.bus_check) m.bus_check();
    ++twin_bytes; ++bus_bytes;
    if(!m.healthy) {m.ssr |= 0x10u | 0x80u | 0x04u; return;} /* framing error */
    const uint8_t miso = m.cs_high ? 0xffu : card_clock(rev8(twin_tdr));
    if(m.scr & 0x10u) {
        if(m.ssr & RDRF) m.ssr |= ORER;
        else {m.rdr = rev8(miso); m.ssr |= RDRF;}
    }
    m.ssr |= 0x80u | 0x04u; /* TDRE and TEND: the byte has gone */
}

uint32_t sci3_host_read(uint32_t address, unsigned width);
void sci3_host_write(uint32_t address, uint32_t value, unsigned width);
void sci3_host_settle(unsigned count);
void sci3_host_fence(void);
uint32_t sci3_host_physical(const void *buffer);
uint32_t sci3_host_address(const void *buffer);
void sci3_host_purge(const void *buffer, unsigned bytes);
uint32_t sci3_host_mask(void);
void sci3_host_unmask(uint32_t before);

uint32_t sci3_host_read(uint32_t address, unsigned width) {
    if(address == TWIN_PCTRA) {assert(width == 4); return twin_pctra;}
    return kui_sci_stream_test_read(address, width);
}
void sci3_host_write(uint32_t address, uint32_t value, unsigned width) {
    switch(address) {
    case TWIN_TDR: assert(width == 1); twin_tdr = (uint8_t)value; return;
    case TWIN_PCTRA: assert(width == 4); twin_pctra = value; return;
    case PDTR: {
        assert(width == 2);
        const bool high = (value & 0x80u) != 0;
        if(high && !m.cs_high) {
            /* As the model's bus callback: deselected only after the last
             * byte has ended, with no error pending. A faulted port (m.healthy
             * false) keeps its error flag, and SCI3 deselects all the same. */
            assert(!m.healthy || (!(m.ssr & 0x38u) && (m.ssr & 0x04u)));
            card.cmd_len = 0;
        }
        m.cs_high = high;
        return;
    }
    case SSR: {
        assert(width == 1);
        const uint8_t before = m.ssr;
        kui_sci_stream_test_write(address, value, width);
        if((before & 0x80u) && !(m.ssr & 0x80u) && (m.scr & 0x20u)) twin_byte();
        return;
    }
    default: kui_sci_stream_test_write(address, value, width);
    }
}
void sci3_host_settle(unsigned count) { kui_sci_stream_test_settle(count); }
void sci3_host_fence(void) { kui_sci_stream_test_fence(); }
uint32_t sci3_host_physical(const void *buffer) { return kui_sci_stream_test_physical(buffer); }
uint32_t sci3_host_address(const void *buffer) { (void)buffer; assert(!"the stream has no block capture"); return 0; }
void sci3_host_purge(const void *buffer, unsigned bytes) { kui_sci_stream_test_purge(buffer, bytes); }
uint32_t sci3_host_mask(void) { assert(!"the stream never masks"); return 0; }
void sci3_host_unmask(uint32_t before) { (void)before; assert(!"the stream never masks"); }
#endif
