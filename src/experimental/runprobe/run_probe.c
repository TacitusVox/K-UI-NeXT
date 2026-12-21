/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI run probe by Michael Goers: a measuring module for the design study
 * "Background reading at wire speed" (21 December 2026). Test only.
 *
 * It answers one question on the console: how long does an unattended run of
 * card blocks last inside a game before the game's own bus traffic cuts it, or
 * before the game's next disc call comes? Nothing here reads data for a game.
 *
 * How it is linked. Makefile.native-standalone-runprobe-test builds stage 1's
 * SCI3 stand-alone reader and renames four public functions in the objects of
 * retail_async.c and sci3.c, so that the functions below sit in front of them:
 *   kui_retail_async_after      arms a probe at the end of one call in eight;
 *   kui_retail_async_call       ends it at the start of the next call;
 *   kui_retail_sdk_sci_dispatch ends it when its interrupt comes first;
 *   kui_sci_stream_stats        prints the probe's rows on the return page.
 * No delivered source changes, and with the renames gone the reader is stage
 * 1's again.
 *
 * A probe. After an EXEC or CHECK that leaves a block in flight, one such call
 * in eight waits for that block (it stays ready for the game), then clocks the
 * card on without a stop: channel 1 takes the receiver's bytes into one fixed
 * word for up to 64 KiB. Its end is a lost byte (a cut), the full count, or
 * the next GD call (alive). The bytes the channel took are its length. The
 * next call gives the port back through SCI3's own end of a reception (its
 * channel restore, module reset and fast setting), so the driver restarts the
 * card where the game needs it, as after any overrun. */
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
    PAUSED = 1, DMA = 2, AREA_BYTES = 513, RUN_BYTES = 0x10000, SAMPLE = 8,
    ERI_EVENT = 0x4e0, RXI_EVENT = 0x500
};
enum { IDLE, ARMED, ENDED };
#define RDR_PHYSICAL UINT32_C(0x1fe00014)
#define PHYSICAL(p) ((uint32_t)(uintptr_t)(p) & UINT32_C(0x1fffffff))

struct sci_registers { volatile uint8_t scr, p0[3], tdr, p1[3], ssr, p2[3], rdr, p3[3], scmr, p4[3], sptr; };
struct dmac_registers { volatile uint32_t sar, dar, tcr, chcr, pad[8], dmaor; };
#define HIDDEN(type, name, address) \
    static inline __attribute__((always_inline)) type *name(void) { \
        type *p = (type *)(uintptr_t)(address); __asm__("" : "+r"(p)); return p; }
HIDDEN(struct sci_registers, sci_base, UINT32_C(0xffe00008))
HIDDEN(struct dmac_registers, dmac_base, UINT32_C(0xffa00010))
HIDDEN(volatile uint16_t, pdtra, UINT32_C(0xff800030))

/* The return page. Each row is a legend line and a line of up to five words,
 * and the page has room for three more rows: the histograms are two 16-bit
 * counts to a word, the first count in the upper half. */
enum { ARMS, BY_IRQ, FOREIGN, SKIPPED, BYTES, RUN_WORDS }; /* RUN ARM IRQ FOR SKIP BYTES */
enum { FULL_SLOT = 7 };
static uint32_t run[RUN_WORDS];
static uint16_t cut[8] __attribute__((aligned(4)));  /* CUT KB 0 1 2 4 8 16 32 FULL */
static uint16_t live[8] __attribute__((aligned(4))); /* LIVE KB 0 1 2 4 8 16 32 */
static uint32_t candidates;
static uint8_t state, ours;
static volatile uint32_t sink;
#define SLOT(c) ((c) ^ 1u)

static struct kui_sci_stream_state *stream(void) { return &kui_retail_async_region.shared.stream; }
static struct kui_sci_stream_stats *totals(void) { return &kui_retail_async_region.shared.stream.stats; }

/* 0: under 1 KiB, then 1, 2, 4, 8, 16 and 32 KiB and up. */
static unsigned size_class(uint32_t bytes) {
    unsigned k = bytes >> 10, c = 0;
    while(k && c < 6u) { k >>= 1; ++c; }
    return c;
}

/* The end of a run: the receiver halted on a whole byte, the channel stopped
 * and counted. From the interrupt this is all that happens; the port and the
 * channel's owner are put back by the next GD call. */
static void stop(bool interrupt) {
    if(state != ARMED) return;
    struct sci_registers *sci = sci_base();
    struct dmac_registers *dmac = dmac_base();
    unsigned status = sci->ssr;
    uint32_t control = dmac->chcr;
    bool full = (control & 2u) != 0, halted = (status & ORER) != 0;
    dmac->chcr = control & ~UINT32_C(1);
    (void)dmac->chcr;
    /* With the channel stopped the receiver fills RDR and halts on the
     * next byte's overrun, about 1.3 us later. */
    for(unsigned n = 512u; n && !(sci->ssr & ORER); --n) {}
    sci->scr = 0;
    (void)*(volatile uint32_t *)(uintptr_t)(PHYSICAL(&sink) | UINT32_C(0xa0000000));
    uint32_t left = dmac->tcr;
    ours = dmac->sar == RDR_PHYSICAL && dmac->dar == PHYSICAL(&sink) && left <= RUN_BYTES;
    state = ENDED;
    if(!ours) { ++run[FOREIGN]; return; }
    uint32_t bytes = RUN_BYTES - left;
    run[BYTES] += bytes;
    if(interrupt) ++run[BY_IRQ];
    if(full) ++cut[SLOT(FULL_SLOT)];
    else ++(halted ? cut : live)[SLOT(size_class(bytes))];
}

/* Give the port back through SCI3's end of a reception. The stopped channel
 * is made to read as one byte short of a block in the area that holds the
 * ready block, so the driver restores the game's channel registers (saved
 * when that block began), empties and resets the receiver, deselects the card
 * and counts one overrun, which is taken back here. The ready block stays
 * ready, and the state is "lost": the next fetch stops the card and starts it
 * again at the block the game needs. */
static void give_back(void) {
    stop(false);
    struct kui_sci_stream_state *s = stream();
    if(ours) {
        struct dmac_registers *dmac = dmac_base();
        dmac->dar = PHYSICAL(s->area[s->fill]) + (AREA_BYTES - 1u);
        dmac->tcr = 1u;
        dmac->chcr = FAKE_END;
    }
    s->state = DMA;
    if(kui_sci_stream_poll(false) == KUI_SCI_STREAM_OVERRUN && ours) --totals()->overruns;
    state = IDLE;
}

/* After the block in flight has arrived: the card selected again, TxD held
 * high, the channel's owner's registers already back in place (they are the
 * driver's saved copy), and the sink armed. */
static void arm(void) {
    struct kui_sci_stream_state *s = stream();
    struct sci_registers *sci = sci_base();
    struct dmac_registers *dmac = dmac_base();
    if(kui_sci_stream_wait() != KUI_SCI_STREAM_OK || s->state != PAUSED || !kui_sci_sd_healthy() ||
       (dmac->chcr & 7u) || (dmac->dmaor & 7u) != 1u) {
        ++run[SKIPPED];
        return;
    }
    sci->sptr = MOSI_HIGH_EIO;
    if((sci->sptr & PIN_CONTROL) != PIN_EXPECTED) { ++run[SKIPPED]; return; }
    *pdtra() = (uint16_t)(*pdtra() & ~(unsigned)CS);
    sci->scr = 0;
    dmac->chcr = 0;
    dmac->sar = RDR_PHYSICAL;
    dmac->dar = PHYSICAL(&sink);
    dmac->tcr = RUN_BYTES;
    dmac->chcr = SINK_CHANNEL;
    sci->scr = RECEIVE; /* the card is clocked on from here */
    state = ARMED;
    ++run[ARMS];
}

void kui_retail_async_call(uint32_t function) {
    if(state != IDLE) give_back();
    kui_run_probe_inner_call(function);
}
void kui_retail_async_after(uint32_t function, int32_t result) {
    kui_run_probe_inner_after(function, result);
    if((function == KUI_GD_EXEC || function == KUI_GD_CHECK) && state == IDLE &&
       stream()->state == DMA && !(++candidates % SAMPLE)) arm();
}
/* The SCI's events while a probe runs belong to the probe. A lost byte, or
 * the channel's full count, is its end; a receive event with the channel
 * still taking bytes is passed over, as the driver's own poll would. */
uint32_t kui_retail_sdk_sci_dispatch(uint32_t event) {
    if(state != IDLE && (event == ERI_EVENT || event == RXI_EVENT)) {
        if(state == ARMED && (event == ERI_EVENT || (sci_base()->ssr & ORER) || (dmac_base()->chcr & 2u)))
            stop(true);
        return 0;
    }
    return kui_run_probe_inner_dispatch(event);
}
/* Asked for only by the return page and the stop page, once, at the end. It
 * reads counters only, as the report it joins: a probe still open there is
 * in ARM and in no length row. */
const struct kui_sci_stream_stats *kui_sci_stream_stats(void) {
    retail_display_values("RUN ARM IRQ FOR SKIP BYTES", run, RUN_WORDS);
    retail_display_values("CUT KB 0 1 2 4 8 16 32 FULL", (const uint32_t *)(const void *)cut, 4u);
    retail_display_values("LIVE KB 0 1 2 4 8 16 32", (const uint32_t *)(const void *)live, 4u);
    return kui_run_probe_inner_stats();
}
