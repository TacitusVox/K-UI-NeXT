/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI run probe by Michael Goers: a measuring module for the design studies
 * "Background reading at wire speed" and "SCI4 inside the Background reader"
 * (20 December 2026). Test only.
 *
 * It answers one question on the console: how long does an unattended run of
 * card blocks last inside a game before the game's own bus traffic cuts it?
 * Nothing here reads data for a game.
 *
 * How it is linked. Makefile.native-standalone-runprobe-test builds stage 1's
 * SCI3 stand-alone reader and renames four public functions in the objects of
 * retail_async.c and sci3.c, so that the functions below sit in front of them:
 *   kui_retail_async_call       passes a call by while a probe runs, or ends it;
 *   kui_retail_async_after      arms a probe at the end of one call in sixteen;
 *   kui_retail_sdk_sci_dispatch ends it when its interrupt comes first;
 *   kui_sci_stream_stats        prints the probe's rows on the return page.
 * No delivered source changes, and with the renames gone the reader is stage
 * 1's again.
 *
 * A probe. After an EXEC or CHECK that leaves a block in flight, one such call
 * in sixteen waits for that block (it stays ready for the game), then clocks
 * the card on without a stop: channel 1 takes the receiver's bytes into one
 * fixed word for up to 64 KiB. While it runs, the game's EXEC, CHECK and drive
 * status calls pass by: the reader does no work in them, as if the drive were
 * seeking, and the game runs freely. A probe ends at a lost byte (a cut), at
 * the full count, at any other GD call (a request started or stopped), or at a
 * passing call that finds the run stopped. The bytes the
 * channel took are its length. The first call that does not pass gives the
 * port back through SCI3's own end of a reception (its channel restore, module
 * reset and fast setting), so the driver restarts the card where the game
 * needs it, as after any overrun. A GD call runs with interrupts masked. */
#include <stdint.h>
#include <stdbool.h>
#include "kui/gd_service.h"
#include "retail_async.h"

void kui_run_probe_inner_call(uint32_t function);
void kui_run_probe_inner_after(uint32_t function, int32_t result);
uint32_t kui_run_probe_inner_dispatch(uint32_t event);
const struct kui_sci_stream_stats *kui_run_probe_inner_stats(void);
void kui_retail_async_call(uint32_t function);
void kui_retail_async_after(uint32_t function, int32_t result);
uint32_t kui_retail_sdk_sci_dispatch(uint32_t event);
const struct kui_sci_stream_stats *kui_sci_stream_stats(void);

enum {
    ORER = 0x20, RECEIVE = 0x50, MOSI_HIGH_EIO = 0x83, PIN_CONTROL = 0x8a,
    PIN_EXPECTED = 0x82, CS = 0x80, SINK_CHANNEL = 0x0911, FAKE_END = 0x4910,
    PAUSED = 1, DMA = 2, AREA_BYTES = 513, RUN_BYTES = 0x10000, SAMPLE = 16,
    FIRST_KIB = 1024, ERI_EVENT = 0x4e0, RXI_EVENT = 0x500
};
enum { IDLE, ARMED, ENDED };
#define RDR_PHYSICAL UINT32_C(0x1fe00014)
#define PHYSICAL(p) ((uint32_t)(uintptr_t)(p) & UINT32_C(0x1fffffff))

struct sci_registers { volatile uint8_t scr, p0[3], tdr, p1[3], ssr, p2[3], rdr, p3[3], scmr, p4[3], sptr; };
struct dmac_registers { volatile uint32_t sar, dar, tcr, chcr, pad[8], dmaor; };
#ifdef RUN_PROBE_HOST
/* The host test of the call rules (tests/test_run_probe_calls.c) gives the
 * registers and the sink's uncached alias. */
extern struct sci_registers run_probe_host_sci;
extern struct dmac_registers run_probe_host_dmac;
extern volatile uint16_t run_probe_host_pdtra;
static struct sci_registers *sci_base(void) { return &run_probe_host_sci; }
static struct dmac_registers *dmac_base(void) { return &run_probe_host_dmac; }
static volatile uint16_t *pdtra(void) { return &run_probe_host_pdtra; }
#else
#define HIDDEN(type, name, address) \
    static inline __attribute__((always_inline)) type *name(void) { \
        type *p = (type *)(uintptr_t)(address); __asm__("" : "+r"(p)); return p; }
HIDDEN(struct sci_registers, sci_base, UINT32_C(0xffe00008))
HIDDEN(struct dmac_registers, dmac_base, UINT32_C(0xffa00010))
HIDDEN(volatile uint16_t, pdtra, UINT32_C(0xff800030))
#endif

/* The return page has room for three rows of up to five words above the
 * reader's. A pair is two 16-bit counts in one word, the first in the upper
 * half: FIRST adds one to the first. */
#define FIRST UINT32_C(0x10000)
/* run, the first row: probes armed and arms skipped; runs that stopped by
 * themselves, seen first by the SCI interrupt and by a GD call; probes ended
 * alive by a call that does not pass, and by anything else (a reconfigured
 * port, the channel found reprogrammed); calls passed by; bytes of all probes.
 * cut and late, the second row: lengths of the runs that stopped by
 * themselves, in KiB classes 0, 1, 2, 4, 8, 16, 32 and the full count, and the
 * bytes past each probe's first KiB. One structure, so that one address
 * serves them all. */
enum { ARMS, ENDS, OTHER, PASSED, BYTES, RUN_WORDS };
static struct {
    uint32_t run[RUN_WORDS];
    uint16_t cut[8];
    uint32_t late, candidates;
    uint8_t state, ours;
} probe __attribute__((aligned(4)));
static volatile uint32_t sink;
#define SLOT(c) ((c) ^ 1u)
/* The resident runs in P1: its physical address and its uncached alias. */
#define SINK_PHYSICAL ((uint32_t)(uintptr_t)&sink - UINT32_C(0x80000000))
#ifdef RUN_PROBE_HOST
#define SINK_UNCACHED (&sink)
#else
#define SINK_UNCACHED ((volatile uint32_t *)((uintptr_t)&sink + UINT32_C(0x20000000)))
#endif

static struct kui_sci_stream_state *stream(void) { return &kui_retail_async_region.shared.stream; }
static struct kui_sci_stream_stats *totals(void) { return &kui_retail_async_region.shared.stream.stats; }

/* 0: under 1 KiB, then 1, 2, 4, 8, 16 and 32 KiB and up, and 7: the full
 * count. A run takes at most RUN_BYTES, so the class never passes 7. */
static unsigned size_class(uint32_t bytes) {
    unsigned k = bytes >> 10, c = 0;
    while(k) { k >>= 1; ++c; }
    return c;
}
/* Who ended a run: a GD call that does not pass, a passing call that found
 * it no longer taking bytes, or the SCI interrupt. */
enum { BY_CALL, BY_PASSING_CALL, BY_INTERRUPT };

/* The end of a run: the receiver halted on a whole byte, the channel stopped
 * and counted. From the interrupt this is all that happens; the port and the
 * channel's owner are put back by the next GD call that does not pass. */
static void __attribute__((noinline)) stop(unsigned by) {
    if(probe.state != ARMED) return;
    struct sci_registers *sci = sci_base();
    struct dmac_registers *dmac = dmac_base();
    unsigned status = sci->ssr;
    uint32_t control = dmac->chcr;
    bool halted = (status & ORER) || (control & 2u);
    dmac->chcr = control & ~UINT32_C(1);
    (void)dmac->chcr;
    /* With the channel stopped the receiver fills RDR and halts on the
     * next byte's overrun, about 1.3 us later. */
    for(unsigned n = 512u; n && !(sci->ssr & ORER); --n) {}
    sci->scr = 0;
    (void)*SINK_UNCACHED;
    uint32_t left = dmac->tcr;
    /* A channel the game reprogrammed no longer writes to the sink. */
    probe.ours = dmac->dar == SINK_PHYSICAL && left <= RUN_BYTES;
    probe.state = ENDED;
    if(!probe.ours) { ++probe.run[OTHER]; return; }
    uint32_t bytes = RUN_BYTES - left;
    probe.run[BYTES] += bytes;
    if(bytes > FIRST_KIB) probe.late += bytes - FIRST_KIB;
    if(halted) {
        probe.run[ENDS] += by == BY_INTERRUPT ? FIRST : 1u;
        ++probe.cut[SLOT(size_class(bytes))];
    } else probe.run[OTHER] += by == BY_CALL ? FIRST : 1u;
}

/* Give the port back through SCI3's end of a reception. The stopped channel
 * is made to read as one byte short of a block in the area that holds the
 * ready block, so the driver restores the game's channel registers (saved
 * when that block began), empties and resets the receiver, deselects the card
 * and counts one overrun, which is taken back here. The ready block stays
 * ready, and the state is "lost": the next fetch stops the card and starts it
 * again at the block the game needs. */
static void give_back(void) {
    stop(BY_CALL);
    struct kui_sci_stream_state *s = stream();
    if(probe.ours) {
        struct dmac_registers *dmac = dmac_base();
        dmac->dar = PHYSICAL(s->area[s->fill]) + (AREA_BYTES - 1u);
        dmac->tcr = 1u;
        dmac->chcr = FAKE_END;
    }
    s->state = DMA;
    if(kui_sci_stream_poll(false) == KUI_SCI_STREAM_OVERRUN && probe.ours) --totals()->overruns;
    probe.state = IDLE;
}

/* After the block in flight has arrived: the card selected again, TxD held
 * high, the channel's owner's registers already back in place (they are the
 * driver's saved copy), and the sink armed. */
static void arm(void) {
    struct kui_sci_stream_state *s = stream();
    struct sci_registers *sci = sci_base();
    struct dmac_registers *dmac = dmac_base();
    bool ready = kui_sci_stream_wait() == KUI_SCI_STREAM_OK && s->state == PAUSED && kui_sci_sd_healthy() &&
        !(dmac->chcr & 7u) && (dmac->dmaor & 7u) == 1u;
    if(ready) {
        sci->sptr = MOSI_HIGH_EIO;
        ready = (sci->sptr & PIN_CONTROL) == PIN_EXPECTED;
    }
    if(!ready) { ++probe.run[ARMS]; return; }
    *pdtra() = (uint16_t)(*pdtra() & ~(unsigned)CS);
    sci->scr = 0;
    dmac->chcr = 0;
    dmac->sar = RDR_PHYSICAL;
    dmac->dar = SINK_PHYSICAL;
    dmac->tcr = RUN_BYTES;
    dmac->chcr = SINK_CHANNEL;
    sci->scr = RECEIVE; /* the card is clocked on from here */
    probe.state = ARMED;
    probe.run[ARMS] += FIRST;
}

/* A passing call: is the run still taking bytes? */
static bool running(void) {
    struct sci_registers *sci = sci_base();
    return sci->scr == RECEIVE && !(sci->ssr & ORER) && (dmac_base()->chcr & 3u) == 1u;
}

void kui_retail_async_call(uint32_t function) {
    if(probe.state == ARMED &&
       (function == KUI_GD_EXEC || function == KUI_GD_CHECK || function == KUI_GD_DRIVE)) {
        if(running()) { ++probe.run[PASSED]; return; }
        stop(BY_PASSING_CALL);
    }
    if(probe.state != IDLE) give_back();
    kui_run_probe_inner_call(function);
}
/* Interrupts stay masked through a GD call, so a probe still armed here was
 * armed before it, and the call was passed by. */
void kui_retail_async_after(uint32_t function, int32_t result) {
    if(probe.state == ARMED) return;
    kui_run_probe_inner_after(function, result);
    if((function == KUI_GD_EXEC || function == KUI_GD_CHECK) && stream()->state == DMA &&
       !(++probe.candidates % SAMPLE)) arm();
}
/* The SCI's events while a probe runs belong to the probe. Its receive
 * event is masked (SPTR.EIO), so its event is a lost byte: the end of the
 * run, or the overrun after the channel's full count. */
uint32_t kui_retail_sdk_sci_dispatch(uint32_t event) {
    if(probe.state != IDLE && (event == ERI_EVENT || event == RXI_EVENT)) {
        stop(BY_INTERRUPT);
        return 0;
    }
    return kui_run_probe_inner_dispatch(event);
}
/* Asked for only by the return page and the stop page, once, at the end. It
 * reads counters only, as the report it joins: a probe still open there is
 * in ARM and in no other count. The third row is the reader's own: blocks
 * its interrupt and the GD calls delivered, waiting calls, SCI levels put
 * back after the game changed them, and its interrupt's entries. */
const struct kui_sci_stream_stats *kui_sci_stream_stats(void) {
    retail_display_values("RUN ARM IRQ REQ PASS BYTES", probe.run, RUN_WORDS);
    retail_display_values("CUT KB 0 1 2 4 8 16 32 F LATE", (const uint32_t *)(const void *)probe.cut, 5u);
    retail_display_values("RDR IRQ CALL WAIT LVL INT", &kui_retail_async_region.engine.stats.irq_blocks, 5u);
    return kui_run_probe_inner_stats();
}
