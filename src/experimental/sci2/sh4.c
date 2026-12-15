/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by TacitusVox
 * Standalone SH-4 SCI bus, no OS or filesystem calls.
 * Register definitions from Renesas R01UH0456EJ0702 §§9,14,15,17–19.
 */
#include "sh4.h"
#include "kui/target.h"
#include <stddef.h>

#define SMR     0xffe00000u
#define BRR     0xffe00004u
#define SCR     0xffe00008u
#define TDR     0xffe0000cu
#define SSR     0xffe00010u
#define RDR     0xffe00014u
#define SCMR    0xffe00018u
#define SPTR    0xffe0001cu
#define STBCR   0xffc00004u
#define IPRB    0xffd00008u
#define PCTRA   0xff80002cu
#define PDTRA   0xff800030u
#define GPIOIC  0xff800048u
#define SAR     0xffa00010u
#define DAR     0xffa00014u
#define TCR     0xffa00018u
#define CHCR(n) (0xffa0000cu + 16u * (n))
#define DMAOR   0xffa00040u

enum {
    CS = 1 << 7, PA7_OUTPUT = 1 << 14, PA7_MODE = 3 << 14,
    SCI_PRIORITY = 0xf0, /* Table 19.5, IPRB[7:4] */
    MSTP_SCI = 1, MSTP_DMAC = 16, DUPLEX = 0x30, RECEIVE = 0x50, TRANSMIT = 0xa0,
    TDRE = 128, RDRF = 64, ORER = 32, ERRORS = 56, TEND = 4,
    W0C = TDRE | RDRF | ERRORS,
    PIN_CONTROL = 0x8a, MOSI_HIGH_EIO = 0x83,
    DMAC_ENABLE = 1, DMAC_END = 2,
    /* DAR increment, SAR fixed, RXI, cycle steal, byte, no interrupt. */
    RX_CHANNEL = (1 << 14) | (9 << 8) | (1 << 4),
    RX_SOURCE = RDR & 0x1fffffffu,
    /* SAR increment, DAR fixed, TXI, cycle steal, byte, no interrupt. */
    TX_CHANNEL = (1 << 12) | (8 << 8) | (1 << 4),
    TX_TARGET = TDR & 0x1fffffffu, TX_BYTES = 512, TX_FRAME = 1 + TX_BYTES + 2
};

#ifndef SCI2_MMIO_TEST
#ifndef KUI_ON_CONSOLE
#error "SCI2 requires Dreamcast SH-4 or the host MMIO test model"
#endif
#define MMIO(type, addr) (*(volatile type *)(uintptr_t)(addr))
#define r8(a) MMIO(uint8_t, a)
#define r16(a) MMIO(uint16_t, a)
#define r32(a) MMIO(uint32_t, a)
#define w8(a, v) (r8(a) = (uint8_t)(v))
#define w16(a, v) (r16(a) = (uint16_t)(v))
#define w32(a, v) (r32(a) = (uint32_t)(v))

/* IPRB updates require SR.BL and a priority readback before unblocking. */
static uint32_t block_irqs(void) {
    uint32_t sr;
    __asm__ volatile("stc sr,%0" : "=r"(sr));
    __asm__ volatile("ldc %0,sr" :: "r"(sr | 0x10000000u) : "t", "memory");
    return sr;
}

static void unblock_irqs(uint32_t sr) {
    __asm__ volatile("ldc %0,sr" :: "r"(sr) : "t", "memory");
}

static uint32_t p1_address(const uint8_t *p) { return (uint32_t)(uintptr_t)p; }

static void invalidate(uint8_t *p, uint32_t size) {
    /* Whole, private, disposable cache lines only. No dirty eviction to RAM. */
    for (uint32_t i = 0; i < size; i += 32)
        __asm__ volatile("ocbi @%0" :: "r"(p + i) : "memory");
}

static void writeback(const uint8_t *p, uint32_t span) {
    /* TX reads physical memory. Keep the slot cached for the next fill. */
    for (uint32_t i = 0; i < span; i += 32)
        __asm__ volatile("ocbwb @%0" :: "r"(p + i) : "memory");
}

static void tx_guard(void) {
    /* TEND may rise during the last bit. Leave SCK enabled past its
     * trailing edge (16 CPU cycles per bit at the stock fast rate). */
    for (unsigned i = 0; i < 32; ++i)
        __asm__ volatile("nop" ::: "memory");
}

static void standby_pause(void) {
    for (unsigned i = 0; i < 80; ++i)
        __asm__ volatile("nop" ::: "memory");
}

static void settle(bool fast) {
    /* >= one bit after BRR, even at one cycle/NOP and 200 MHz. */
    for (unsigned i = fast ? 32u : 640u; i; --i)
        __asm__ volatile("nop" ::: "memory");
}
#endif

static struct sci2_sh4 *owner;

static bool ready(const struct sci2_sh4 *p) {
    return p && owner == p && !p->poisoned && !p->active;
}

static bool clocks_on(void) {
    return !(r8(STBCR) & (MSTP_SCI | MSTP_DMAC));
}

/* Record the exact read that failed. Reading registers again after
 * stopping the channel can erase the distinction between arm and cleanup. */
static bool mismatch(struct sci2_arm_issue *issue, const char *site, uint32_t value) {
    if (issue) {
        issue->site = site;
        issue->value = value;
    }
    return false;
}

static inline bool matches(struct sci2_arm_issue *issue, const char *site,
                           uint32_t value, uint32_t expected) {
    return value == expected || mismatch(issue, site, value);
}

static const char *channel_conflict(struct sci2_arm_issue *issue) {
    /* Dreamcast BIOS can leave channel 2 armed for external requests.
     * The standalone caller must keep graphics DMA quiescent. */
    /* Sega, Dreamcast/Dev.Box System Architecture p. 29: channel 0
     * belongs to hardware. Software must not even read its registers. */
    uint32_t c2 = r32(CHCR(2));
    if ((c2 & 3u) == DMAC_ENABLE && (c2 & 0xf00u) != 0x200u) {
        mismatch(issue, "CH2", c2);
        return "CH2 busy";
    }
    uint32_t c3 = r32(CHCR(3));
    if ((c3 & 3u) == DMAC_ENABLE) {
        mismatch(issue, "CH3", c3);
        return "CH3 busy";
    }
    return NULL;
}

static bool dma_ready(const struct sci2_sh4 *p, struct sci2_arm_issue *issue) {
    return matches(issue, "STBCR", r8(STBCR) & (MSTP_SCI | MSTP_DMAC), 0) &&
           matches(issue, "DMAOR", r32(DMAOR), p->dmaor) && !channel_conflict(issue);
}

static bool parked(const struct sci2_sh4 *p, struct sci2_arm_issue *issue) {
    return dma_ready(p, issue) && matches(issue, "CH1", r32(CHCR(1)), p->channel) &&
           matches(issue, "SAR", r32(SAR), p->sar) && matches(issue, "DAR", r32(DAR), p->dar) &&
           matches(issue, "TCR", r32(TCR), p->count);
}

static bool restore_channel(const struct sci2_sh4 *p) {
    w32(SAR, p->sar);
    w32(DAR, p->dar);
    w32(TCR, p->count);
    w32(CHCR(1), p->channel);
    return parked(p, NULL);
}

static bool tx_matches(uint32_t source, uint32_t count, struct sci2_arm_issue *issue) {
    return matches(issue, "TCR", r32(TCR), count) && matches(issue, "SAR", r32(SAR), source) &&
           matches(issue, "DAR", r32(DAR), TX_TARGET) && matches(issue, "CH1", r32(CHCR(1)), TX_CHANNEL);
}

static bool tx_terminal(const struct sci2_sh4 *p) {
    return tx_matches(p->physical + p->size, 0, NULL);
}

static bool held_matches(const struct sci2_sh4 *p, struct sci2_arm_issue *issue) {
    return p->tx_staged ? tx_matches(p->prepared & 0x1fffffffu, TX_FRAME, issue)
                        : tx_matches(p->physical + p->size, 0, issue);
}

/* IRQs blocked. Check the exact disabled descriptor even on abort. */
static bool release_tx(struct sci2_sh4 *p) {
    bool ok = !p->tx_held || (dma_ready(p, NULL) && held_matches(p, NULL) && restore_channel(p));
    p->prepared = 0;
    p->tx_held = false;
    p->tx_staged = false;
    return ok;
}

static bool set_cs(bool low) {
    if ((r32(PCTRA) & PA7_MODE) != PA7_OUTPUT || (r16(GPIOIC) & CS))
        return false;
    uint16_t v = r16(PDTRA);
    w16(PDTRA, low ? (v & ~CS) : (v | CS));
    return ((r16(PDTRA) & CS) == 0) == low;
}

static bool idle(void) {
    return (r8(SSR) & 0xfcu) == (TDRE | TEND);
}

static bool configure(bool fast) {
    /* f_SCK = 50 MHz / (4 * (BRR + 1)) at CKS=0. */
    uint8_t brr = fast ? 0 : 31;
    w8(SCR, 0);
    w8(SCMR, 0);
    w8(SMR, 0x80);
    w8(BRR, brr);
    settle(fast);
    w8(SPTR, 0);
    w8(SCR, DUPLEX);
    return r8(SCR) == DUPLEX && !r8(SCMR) && r8(SMR) == 0x80 &&
           r8(BRR) == brr && !(r8(SPTR) & PIN_CONTROL) && idle();
}

static bool select_card(void *ctx, bool selected) {
    struct sci2_sh4 *p = ctx;
    if (!ready(p))
        return false;
    uint32_t sr = block_irqs();
    bool restored = release_tx(p);
    bool ok = restored && clocks_on() && r8(SCR) == DUPLEX && set_cs(selected);
    if (!ok) {
        (void)set_cs(false);
        p->fault = restored ? "CS control" : "TX DMA restore";
    }
    p->poll_due = false;
    p->selected = selected;
    p->poisoned = !ok;
    unblock_irqs(sr);
    return ok;
}

static bool speed(void *ctx, bool fast) {
    struct sci2_sh4 *p = ctx;
    if (!ready(p) || p->selected)
        return false;
    p->poisoned = !parked(p, NULL) || r8(SCR) != DUPLEX || !idle() || !configure(fast);
    if (p->poisoned) p->fault = "clock setup";
    p->fast = fast;
    return !p->poisoned;
}

static uint8_t reverse(uint8_t x) {
    unsigned v = ((x & 0x55u) << 1) | ((x >> 1) & 0x55u);
    v = ((v & 0x33u) << 2) | ((v >> 2) & 0x33u);
    return (uint8_t)((v << 4) | (v >> 4));
}

/* An idle SSR read must precede every send. Keep the receive byte raw
 * for ready polls, since bit reversal preserves exactly 0xff. */
static inline void send_raw(uint8_t byte) {
    w8(TDR, byte);
    w8(SSR, W0C & ~TDRE);
}

static inline bool receive_raw(uint8_t *byte) {
    for (unsigned i = 0; i < 16384; ++i) {
        uint8_t status = r8(SSR);
        if (status & ERRORS) break;
        if ((status & (TDRE | RDRF | TEND)) == (TDRE | RDRF | TEND)) {
            *byte = r8(RDR);
            w8(SSR, W0C & ~RDRF);
            return true;
        }
    }
    return false;
}

static enum sci2_result byte_failure(struct sci2_sh4 *p, const char *fault) {
    uint32_t sr = block_irqs();
    (void)release_tx(p);
    (void)set_cs(false);
    p->fault = fault;
    p->poisoned = true;
    unblock_irqs(sr);
    return SCI2_POISONED;
}

static bool exchange(void *ctx, uint8_t tx, uint8_t *rx) {
    struct sci2_sh4 *p = ctx;
    if (!ready(p) || !rx)
        return false;
    if (clocks_on() && r8(SCR) == DUPLEX && idle()) {
        uint8_t byte;
        send_raw(reverse(tx));
        if (receive_raw(&byte)) {
            *rx = reverse(byte);
            return true;
        }
    }
    (void)byte_failure(p, "SCI byte");
    return false;
}

static bool tx_selected(struct sci2_arm_issue *issue) {
    return matches(issue, "IPRB", r16(IPRB) & SCI_PRIORITY, 0) &&
           matches(issue, "GPIOIC", r16(GPIOIC) & CS, 0) &&
           matches(issue, "PCTRA", r32(PCTRA) & PA7_MODE, PA7_OUTPUT) &&
           matches(issue, "PDTRA", r16(PDTRA) & CS, 0) &&
           matches(issue, "SPTR", r8(SPTR) & PIN_CONTROL, 0) &&
           matches(issue, "SMR", r8(SMR), 0x80) &&
           matches(issue, "BRR", r8(BRR), 0) && matches(issue, "SCMR", r8(SCMR), 0);
}

/* prepare validated and flushed this disjoint slot. Even a rejected
 * block needs ready polling, so only start_tx may enable the channel. */
static bool stage_frame(struct sci2_sh4 *p) {
    uint32_t sr = block_irqs();
    bool owned = dma_ready(p, NULL) && tx_terminal(p);
    bool ok = owned && tx_selected(NULL) && r8(SCR) == DUPLEX && idle();
    if (ok) {
        uint32_t source = p->prepared & 0x1fffffffu;
        w32(SAR, source);
        w32(TCR, TX_FRAME);
        owned = tx_matches(source, TX_FRAME, NULL);
        p->tx_staged = owned;
        if (owned) ++p->staged_frames;
    }
    if (!owned) p->tx_held = false; /* Never retry a failed ownership check. */
    unblock_irqs(sr);
    return ok && owned;
}

enum sci2_result sci2_sh4_tx_poll(void *ctx, uint32_t limit, uint32_t *busy) {
    struct sci2_sh4 *p = ctx;
    if (!ready(p) || !p->selected || !p->fast || !busy || !limit ||
        !(p->tx_held || (p->isolated_tx && p->poll_due)))
        return SCI2_ARGUMENT;
    p->poll_due = false;
    /* Stay in duplex for the entire wait. The SD layer has already
     * validated the response. No new DMA can start until this succeeds. */
    if (!clocks_on() || r8(SCR) != DUPLEX) return byte_failure(p, "TX poll state");
    for (uint32_t n = 0; n < limit; ++n) {
        uint8_t byte;
        if (!idle()) return byte_failure(p, "TX poll idle");
        send_raw(0xff);
        if (!receive_raw(&byte)) return byte_failure(p, "TX poll byte");
        if (byte == 0xff) {
            *busy = n;
            return SCI2_OK;
        }
        if (!n && p->stage_tx && p->reuse_tx && p->prepared && !p->tx_staged &&
            !stage_frame(p))
            return byte_failure(p, "TX stage");
    }
    *busy = limit;
    return byte_failure(p, "TX poll timeout");
}

/* Stop clocks separately from DMA. Never operate a foreign descriptor. */
static const char *stop_owned(struct sci2_sh4 *p, bool *complete) {
    if (!clocks_on()) return "clock stopped";
    uint8_t request = p->transmitting ? TRANSMIT : RECEIVE;
    uint32_t channel = p->transmitting ? TX_CHANNEL : RX_CHANNEL;
    uint8_t scr = r8(SCR);
    if (scr != request && scr != 0) return "SCR changed";
    w8(SCR, 0);
    uint32_t control = r32(CHCR(1));
    uint32_t src = r32(SAR), dst = r32(DAR);
    if ((control & ~DMAC_END) != (channel | DMAC_ENABLE)) return "CHCR1 changed";
    if (p->transmitting ? dst != TX_TARGET : src != RX_SOURCE) return "port address";
    if ((p->transmitting ? src : dst) - p->physical > p->size) return "buffer span";
    *complete = (control & DMAC_END) != 0;
    w32(CHCR(1), channel); /* TE was sampled above, DE now clear. */
    if (!scr) return "SCR off";
    if (r32(CHCR(1)) != channel) return "CH1 stop";
    if (r8(SCR)) return "SCR stop";
    if (r32(DMAOR) != p->dmaor) return "DMAOR changed";
    return channel_conflict(NULL);
}

/* IRQs stay blocked from descriptor verification through enable. */
static bool enable_channel(struct sci2_sh4 *p, uint32_t channel, uint8_t request) {
    struct sci2_arm_issue *issue = p->transmitting ? &p->arm_issue : NULL;
    w32(CHCR(1), channel | DMAC_ENABLE);
    if (matches(issue, "CH1.on", r32(CHCR(1)), channel | DMAC_ENABLE)) {
        w8(SCR, request);
        if (matches(issue, "SCR.on", r8(SCR), request)) return true;
    }
    bool ignored;
    (void)stop_owned(p, &ignored);
    return false;
}

/* Only arm while SCI requests are off and the descriptor is disabled.
 * Do not trust the control register alone as proof of the transfer span. */
static bool arm(struct sci2_sh4 *p, bool reuse) {
    uint32_t channel = p->transmitting ? TX_CHANNEL : RX_CHANNEL;
    uint32_t src = p->transmitting ? p->physical : RX_SOURCE;
    uint32_t dst = p->transmitting ? TX_TARGET : p->physical;
    uint8_t request = p->transmitting ? TRANSMIT : RECEIVE;
    w32(SAR, src);
    if (!reuse) w32(DAR, dst);
    w32(TCR, p->size);
    if (!reuse) w32(CHCR(1), channel);
    struct sci2_arm_issue *issue = p->transmitting ? &p->arm_issue : NULL;
    if (!matches(issue, "SAR.set", r32(SAR), src) || !matches(issue, "DAR.set", r32(DAR), dst) ||
        !matches(issue, "TCR.set", r32(TCR), p->size) || !matches(issue, "CH1.set", r32(CHCR(1)), channel))
        return false;
    return enable_channel(p, channel, request);
}

/* Both receive modes own whole lines. Only the cache operation rounds up. */
static uint32_t cache_span(uint32_t bytes) {
    return (bytes + 31u) & ~31u;
}

static bool start_rx(void *ctx, uint8_t *wire, uint32_t bytes, bool keep_tail) {
    struct sci2_sh4 *p = ctx;
    if (!ready(p) || p->tx_held || p->prepared || !p->fast || !p->selected ||
        !wire || !bytes || bytes > 128u * 1024u ||
        (keep_tail ? bytes < 514u : (bytes & 31u)))
        return false;
    uint32_t size = bytes - (keep_tail ? 1u : 0u);
    uint32_t span = cache_span(bytes);
    uint32_t addr = p1_address(wire);
    if ((addr & 31u) || addr < 0x8c000000u || addr > 0x8d000000u - span)
        return false;

    if (!parked(p, NULL)) {
        uint32_t sr = block_irqs();
        (void)set_cs(false);
        unblock_irqs(sr);
        p->poisoned = true;
        p->fault = "DMA changed";
        return false;
    }
    invalidate(wire, span);
    uint32_t sr = block_irqs();
    bool ok = parked(p, NULL) && !(r16(IPRB) & SCI_PRIORITY) &&
              (r32(PCTRA) & PA7_MODE) == PA7_OUTPUT && !(r16(PDTRA) & CS) &&
              r8(SCR) == DUPLEX && idle();
    if (ok) {
        p->physical = addr & 0x1fffffffu;
        p->wire = wire;
        p->size = size;
        p->keep_tail = keep_tail;
        p->transmitting = false;
        /* Preload the TxD latch before TE releases the pin. */
        w8(SPTR, MOSI_HIGH_EIO);
        w8(SCR, 0);
        /* SPTR bit 0 samples RxD even when TxD is driven high. */
        ok = !r8(SCR) && (r8(SPTR) & PIN_CONTROL) == 0x82;
    }
    if (ok) ok = arm(p, false);
    if (!ok) {
        p->fault = "DMA arm";
        (void)set_cs(false);
    }
    p->active = ok;
    p->poisoned = !ok;
    unblock_irqs(sr);
    return ok;
}

static bool start(void *ctx, uint8_t *wire, uint32_t size) {
    return start_rx(ctx, wire, size, false);
}

/* In a continuing CMD18, finish DMA one byte before the end of the CRC.
 * The final CRC byte lands in RDR and the first fill byte causes ORER. */
static bool start_stream(void *ctx, uint8_t *wire, uint32_t bytes) {
    return start_rx(ctx, wire, bytes, true);
}

/* Clearing DE is not a drain acknowledgement (§14.3.6). Even a stable
 * partial count cannot authorize reset, slot reuse or a second transfer. */
static bool rx_terminal(const struct sci2_sh4 *p) {
    return !r32(TCR) && r32(DAR) == p->physical + p->size &&
           r32(SAR) == RX_SOURCE && r32(CHCR(1)) == RX_CHANNEL;
}

static bool standby(uint8_t value) {
    w8(STBCR, value);
    standby_pause();
    for (unsigned i = 0; i < 32; ++i)
        if (r8(STBCR) == value)
            return true;
    return false;
}

static bool recover(struct sci2_sh4 *p, uint8_t *tail) {
    if (!restore_channel(p) || !set_cs(false))
        return false;
    uint8_t status = r8(SSR);
    if ((status & ERRORS) != ORER)
        return false;
    if (status & RDRF)
        *tail = r8(RDR);
    else if (p->keep_tail)
        return false;
    w8(SSR, W0C & ~(status & (RDRF | ORER)));
    if (r8(SSR) & (RDRF | ERRORS))
        return false;
    /* Reset only SCI. Never touch its registers until resume is confirmed. */
    uint8_t saved = r8(STBCR);
    bool stopped = standby(saved | MSTP_SCI);
    if (!standby(saved) || !stopped)
        return false;
    if (r8(SCR)) {
        w8(SCR, 0);
        return false;
    }
    return !r8(SMR) && r8(BRR) == 255 && !r8(SCMR) && idle() &&
           (r8(SPTR) & PIN_CONTROL) == 0x82 && configure(true) && set_cs(true);
}

static enum sci2_result finish(void *ctx) {
    struct sci2_sh4 *p = ctx;
    if (!p || owner != p || !p->active || p->poisoned || p->transmitting)
        return SCI2_POISONED;

    /* No global mask here. After the terminal count, one byte fills RDR
     * and another sets ORER. Limit polls even for dead clocks. */
    uint8_t status = 0, tail = 0;
    for (uint32_t i = 0; i < 65536u + 256u * p->size; ++i) {
        if (!clocks_on())
            break;
        status = r8(SSR);
        if (status & ERRORS)
            break;
    }
    uint32_t sr = block_irqs();
    bool complete = false;
    const char *reason = stop_owned(p, &complete);
    if (reason)
        p->fault = reason;
    else if (!(status & ERRORS))
        p->fault = "DMA timeout";
    else if ((status & ERRORS) != ORER || (r8(SSR) & ERRORS) != ORER ||
             (r16(IPRB) & SCI_PRIORITY) || (r8(SPTR) & PIN_CONTROL) != 0x82 ||
             (r16(PDTRA) & CS) || r8(SMR) != 0x80 || r8(BRR) || r8(SCMR))
        p->fault = "SCI capture";
    else if (!complete)
        p->fault = "DMA short";
    else if (!rx_terminal(p))
        p->fault = "DMA end mismatch";
    else if (p->keep_tail && !(status & RDRF))
        p->fault = "Missing SCI tail";
    else if (!recover(p, &tail))
        p->fault = "SCI reset";
    bool ok = !p->fault;
    if (!ok) (void)set_cs(false);
    p->poisoned = !ok;
    unblock_irqs(sr);

    if (!ok)
        return SCI2_POISONED;
    invalidate(p->wire, cache_span(p->size + p->keep_tail));
    /* RDR uses the same bit order as the capture. Append only after full
     * ownership, reset and cache checks so the last line keeps the patch. */
    if (p->keep_tail)
        p->wire[p->size] = tail;
    p->active = false;
    return SCI2_OK;
}

static uint32_t tx_address(const uint8_t *wire, uint32_t span) {
    uint32_t addr = wire ? p1_address(wire) : 0;
    if ((addr & 31u) || addr < 0x8c000000u || addr > 0x8d000000u - span)
        return 0;
    return addr;
}

bool sci2_sh4_tx_prepare(void *ctx, const uint8_t *wire) {
    struct sci2_sh4 *p = ctx;
    if (!p || owner != p || p->poisoned || !p->active || !p->transmitting ||
        p->size != TX_FRAME || p->prepared)
        return false;
    uint32_t span = cache_span(TX_FRAME);
    uint32_t addr = tx_address(wire, span);
    uint32_t next = addr & 0x1fffffffu;
    if (!addr || (next < p->physical + span && p->physical < next + span))
        return false;
    writeback(wire, span);
    p->prepared = addr;
    return true;
}

/* The card has accepted a write command. Any failure, even before arming,
 * leaves the SD transaction unfinished, so keep the bus quarantined. */
static bool start_tx(struct sci2_sh4 *p, const uint8_t *wire, uint32_t size) {
    if (!ready(p)) return false;
    uint32_t span = cache_span(size);
    uint32_t addr = tx_address(wire, span);
    bool staged = p->tx_staged;
    bool reuse = p->tx_held && p->reuse_tx && size == TX_FRAME;
    p->poll_due = false;
    bool valid = p->fast && p->selected && addr &&
                 (!p->isolated_tx || (size == TX_FRAME && !p->reuse_tx && !p->stage_tx)) &&
                 (!staged || (reuse && addr == p->prepared));
    if (valid && (size != TX_FRAME || p->prepared != addr)) writeback(wire, span);
    uint32_t sr = block_irqs();
    struct sci2_arm_issue *issue = &p->arm_issue;
    bool ok = valid;
    if (ok && reuse) {
        ok = dma_ready(p, issue) && held_matches(p, issue);
        if (!ok) p->tx_held = false; /* Lost ownership. Do not attempt restore. */
    } else if (ok) {
        ok = p->tx_held ? release_tx(p) : parked(p, issue);
    }
    if (ok) ok = tx_selected(issue) && matches(issue, "SCR", r8(SCR), DUPLEX) &&
                 matches(issue, "SSR", r8(SSR) & 0xfcu, TDRE | TEND);
    if (ok) {
        w8(SCR, 0);
        ok = matches(issue, "SCR.off", r8(SCR), 0);
    }
    if (ok) {
        p->tx_held = false;
        p->tx_staged = false;
        p->prepared = 0;
        p->physical = addr & 0x1fffffffu;
        p->size = size;
        p->transmitting = true;
        ok = staged ? enable_channel(p, TX_CHANNEL, TRANSMIT) : arm(p, reuse);
    }
    if (!ok) {
        issue->path = staged ? 'S' : reuse ? 'H' : 'F';
        p->fault = valid ? "TX DMA arm" : "TX buffer or state";
        (void)release_tx(p);
        (void)set_cs(false);
    }
    p->active = ok;
    p->poisoned = !ok;
    if (ok && p->isolated_tx) {
        /* Drop BL as usual. Keep only maskable IRQs out while channel 1
         * owns this one 515-byte frame. The caller may fill the inactive
         * slot, but always calls finish, even on a preparation failure. */
        p->saved_imask = (uint8_t)(sr & 0xf0u);
        sr |= 0xf0u;
    }
    unblock_irqs(sr);
    return ok;
}

bool sci2_sh4_tx_start(void *ctx, const uint8_t *wire) {
    return start_tx(ctx, wire, TX_BYTES);
}

bool sci2_sh4_tx_frame(void *ctx, const uint8_t *wire) {
    return start_tx(ctx, wire, TX_FRAME);
}

static enum sci2_result finish_tx(struct sci2_sh4 *p, uint8_t *first) {
    if (!p || owner != p || !p->active || p->poisoned || !p->transmitting)
        return SCI2_POISONED;

    /* DMA completion only means the final byte has entered TDR. Wait
     * separately for the shift register to drain before returning ownership. */
    bool drained = false;
    for (unsigned i = 0; i < 65536u; ++i) {
        if (!clocks_on() || r32(DMAOR) != p->dmaor) break;
        uint32_t control = r32(CHCR(1));
        if ((control & ~DMAC_END) != (TX_CHANNEL | DMAC_ENABLE)) break;
        uint8_t status = r8(SSR);
        if (status & (ERRORS | RDRF)) break;
        if ((control & DMAC_END) && (status & (TDRE | TEND)) == (TDRE | TEND)) {
            tx_guard();
            drained = true;
            break;
        }
    }
    uint32_t sr = block_irqs();
    bool complete = false;
    bool good = drained && clocks_on() && idle() && tx_selected(NULL);
    const char *reason = stop_owned(p, &complete);
    if (reason)
        p->fault = reason;
    else if (!good)
        p->fault = drained ? "TX SCI state" : "TX error or timeout";
    else if (!complete || !tx_terminal(p))
        p->fault = "TX DMA end mismatch";
    else {
        p->tx_held = p->reuse_tx && p->size == TX_FRAME;
        if (!p->tx_held && !restore_channel(p)) p->fault = "TX DMA restore";
    }
    if (!p->fault) {
        /* No overrun in transmit-only mode. Keep CS asserted for the
         * caller's CRC (sector mode) or response (whole-frame mode). */
        w8(SCR, DUPLEX);
        if (r8(SCR) != DUPLEX || !idle()) p->fault = "TX duplex restore";
        /* Start the first response byte now, while the IRQ mask still
         * protects the preceding idle check. Overlap it with teardown. */
        else if (first) send_raw(0xff);
    }
    if (p->fault) {
        (void)release_tx(p);
        (void)set_cs(false);
        p->poisoned = true;
    } else {
        p->transmitting = false;
        p->active = false;
    }
    if (p->isolated_tx) {
        /* All success, timeout, cancellation and ownership-error exits
         * return the incoming IMASK. Never mask a card programming wait. */
        sr = (sr & ~0xf0u) | p->saved_imask;
        p->poll_due = !p->poisoned;
    }
    unblock_irqs(sr);
    if (p->poisoned) return SCI2_POISONED;
    if (first) {
        uint8_t byte;
        if (!receive_raw(&byte)) return byte_failure(p, "TX reply byte");
        *first = reverse(byte);
    }
    return SCI2_OK;
}

enum sci2_result sci2_sh4_tx_finish(void *ctx) {
    return finish_tx(ctx, 0);
}

enum sci2_result sci2_sh4_tx_finish_reply(void *ctx, uint8_t *first) {
    struct sci2_sh4 *p = ctx;
    if (!p || !first || !p->reuse_tx || p->size != TX_FRAME) return SCI2_ARGUMENT;
    return finish_tx(p, first);
}

static bool restore(const struct sci2_sh4 *p) {
    if (!parked(p, NULL) || !set_cs(false))
        return false;
    w8(SCR, 0);
    w8(SPTR, p->pins);
    w8(SCMR, p->smart);
    w8(SMR, p->mode);
    w8(BRR, p->divisor);
    w8(TDR, p->data);
    w32(PCTRA, (r32(PCTRA) & ~PA7_MODE) | p->pa_mode);
    w16(IPRB, (r16(IPRB) & ~SCI_PRIORITY) | p->priority);
    return (r16(IPRB) & SCI_PRIORITY) == p->priority &&
           (r32(PCTRA) & PA7_MODE) == p->pa_mode && !r8(SCR) &&
           (r8(SPTR) & PIN_CONTROL) == p->pins && r8(SCMR) == p->smart &&
           r8(SMR) == p->mode && r8(BRR) == p->divisor && idle() &&
           (!p->was_stopped || standby(r8(STBCR) | MSTP_SCI));
}

const char *sci2_sh4_fault(const struct sci2_sh4 *p) {
    return p && p->fault ? p->fault : "none";
}

static const char *unavailable(void) {
    if (r8(STBCR) & MSTP_DMAC) return "DMAC clock off";
    if (r32(CHCR(1)) & 7u) return "DMA1 busy";
    if ((r32(DMAOR) & 7u) != 1) return "DMAOR disabled/error";
    if (channel_conflict(NULL)) return "other DMA active";
    if ((r16(GPIOIC) & CS) ||
        ((r32(PCTRA) & PA7_OUTPUT) && !(r16(PDTRA) & CS)))
        return "PA7 in use";
    return 0;
}

bool sci2_sh4_open(struct sci2_sh4 *p, struct sci2_io *out) {
    if (!p || !out || p->poisoned)
        return false;
    uint32_t sr = block_irqs();
    if (owner == p) {
        unblock_irqs(sr);
        return false;
    }
    p->fault = owner ? "SCI already claimed" : unavailable();
    if (p->fault) {
        unblock_irqs(sr);
        return false;
    }

    /* A previous reader may have released a sleeping SCI. Only wake
     * this module, and never read the SCI registers before confirmation. */
    uint8_t saved = r8(STBCR);
    bool sleeping = (saved & MSTP_SCI) != 0;
    if (sleeping && !standby(saved & ~MSTP_SCI)) p->fault = "SCI wake";
    else if (r8(SCR) || !idle()) p->fault = "SCI busy";
    else if (r8(SPTR) & 10) p->fault = "SCI pin in use";
    if (p->fault) {
        if (sleeping && !(r8(STBCR) & MSTP_SCI) && !standby(saved))
            p->poisoned = true;
        unblock_irqs(sr);
        return false;
    }
    *p = (struct sci2_sh4){
        .was_stopped = sleeping,
        .sar = r32(SAR), .dar = r32(DAR), .count = r32(TCR),
        .channel = r32(CHCR(1)), .dmaor = r32(DMAOR),
        .pa_mode = r32(PCTRA) & PA7_MODE, .priority = r16(IPRB) & SCI_PRIORITY,
        .pins = r8(SPTR) & PIN_CONTROL, .mode = r8(SMR),
        .divisor = r8(BRR), .data = r8(TDR), .smart = r8(SCMR)
    };
    owner = p;
    w16(IPRB, r16(IPRB) & ~SCI_PRIORITY);
    w16(PDTRA, r16(PDTRA) | CS);
    w32(PCTRA, (r32(PCTRA) & ~PA7_MODE) | PA7_OUTPUT);
    bool ok = !(r16(IPRB) & SCI_PRIORITY) && set_cs(false) && configure(false);
    if (!ok) {
        p->fault = "SCI/PA7 setup";
        if (restore(p)) owner = 0;
        else p->poisoned = true;
    }
    unblock_irqs(sr);
    if (ok)
        *out = (struct sci2_io){p, select_card, speed, exchange, start, finish, start_stream};
    return ok;
}

bool sci2_sh4_close(struct sci2_sh4 *p) {
    if (!p || owner != p)
        return false;
    bool abandoned = false;
    if (p->active && !p->poisoned) {
        if (!p->transmitting) (void)finish(p);
        else abandoned = sci2_sh4_tx_finish(p) == SCI2_OK;
    }
    uint32_t sr = block_irqs();
    if (!release_tx(p)) {
        (void)set_cs(false);
        p->fault = "TX DMA restore";
        p->poisoned = true;
    }
    if (abandoned) {
        /* The abandoned write still lacks a confirmed response. */
        (void)set_cs(false);
        p->fault = "TX cancelled";
        p->poisoned = true;
    }
    bool ok = !p->poisoned && clocks_on() &&
              r8(SCR) == DUPLEX && restore(p);
    if (ok)
        owner = 0;
    else {
        if (!p->fault) p->fault = "SCI restore";
        p->poisoned = true;
    }
    unblock_irqs(sr);
    return ok;
}
