/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI read-boundary timeline by Michael Goers: a measuring module for the
 * read timer's control, SCI3 stage 1 (21 December 2026). Test only.
 *
 * The phase breakdown (docs/bgphase-result.md) left 3.55 s of DOA2's 6.40 s
 * of non-data wait outside the blocks of a read. This splits each read's
 * whole time, from the start of the GD call that accepted it to the moment
 * its last sector is delivered, into what the card path was doing, in raw
 * TMU0 ticks on the return page (docs/bgbound-test.md). It reads TMU0 and
 * the reader's state and never writes a timer. Nothing here reads data for a
 * game or changes what the reader does.
 *
 * How it is linked. Makefile.native-standalone-bgbound-test builds the read
 * timer's control (KUI_BG_RUN=0) with KUI_BG_BOUND=1 and renames, each in the
 * one object that defines it:
 *   sci3.o       kui_sci_stream_fetch, _poll, _wait
 *   retail_gd.o  kui_retail_gd_progress
 * Inside sci3.c, kui_sci_stream_wait and kui_sci_stream_stop call the renamed
 * poll and wait. The timer (bg_time.c) tells this module at each GD call's
 * end (kui_bg_bound_after), and gives the call's start.
 *
 * The timeline. While a read is followed, every tick belongs to one state:
 *   DMA     a block on the wire, from its DMA start until a poll or wait
 *           ends the reception
 *   FETCH   inside a fetch that carries the stream on (token search, arming;
 *           or a whole block by programmed bytes)
 *   RST     inside a fetch that starts the stream afresh (CMD12, CMD18)
 *   START   from the accepting call's start to the read's first fetch (or
 *           the end of a block that was already on the wire)
 *   OK      the card idle after a block that ended well
 *   OVR     the card idle after a block that was lost (an overrun)
 *   END     the card idle after the read's last block, until the service
 *           reports the read done (that block's check and copy)
 * The state's ticks are added at each change. A read is followed from the
 * accepting call's start until the service reports it done, or until a call
 * ends with it no longer pending or replaced (an abort). Words (ticks unless
 * a count), three rows (a fourth, of the longest spans, did not fit):
 *   RD   N (reads followed), TOTAL (their ticks), DMA, FETCH
 *   RS   N (restart fetches), RST, OVRN (blocks lost), LOST (their DMA
 *        ticks, start to end)
 *   ID   START, OK, OVR, END
 * TMU0 counts down at 781,250 ticks a second; a difference is modulo 2^32.
 *
 * With KUI_BG_ENDS (Makefile.native-standalone-bgends-test, docs/bgends-test.md)
 * the RS row gives way to one that splits END, the time from a read's last
 * block to the report that it is done (21 December 2026). Restarts are then
 * FETCH time (the six states still sum to TOTAL) and lost blocks are not
 * counted. The row:
 *   EN   IRQN (reads whose last block a poll in the interrupt ended), IRQT
 *        (their END ticks), LEFT (for those reads, receptions the interrupt
 *        ended after the last GD call before the report), CALLS (GD calls
 *        that ended while a read was followed) */
#include <stdint.h>
#include <stdbool.h>
#include "kui/gd_service.h"
#include "retail_async.h"

#ifdef BG_TIME_HOST
extern uint32_t bg_time_host_tcnt(void);
#define TCNT0 bg_time_host_tcnt()
#else
#define TCNT0 (*(volatile const uint32_t *)(uintptr_t)UINT32_C(0xffd8000c))
#endif
#define R kui_retail_async_region

/* sci3.c's stream states (its enum: CLOSED, PAUSED, DMA, LOST). */
enum { STREAM_PAUSED = 1, STREAM_DMA = 2 };

enum kui_sci_stream_result kui_bg_bound_inner_fetch(uint32_t lba, uint32_t token_limit, bool polled);
enum kui_sci_stream_result kui_bg_bound_inner_poll(bool interrupt);
enum kui_sci_stream_result kui_bg_bound_inner_wait(void);
void kui_bg_bound_inner_progress(struct kui_retail_gd *s, uint32_t sectors, uint32_t error);
void kui_bg_bound_after(uint32_t now, uint32_t call_start);
const uint32_t *kui_bg_bound_rows(void);

enum { READS, TOTAL, T_DMA, T_FETCH, RSTN, T_RST, OVRN, LOST,
       T_START, T_OK, T_OVR, T_END, WORDS };
#if KUI_BG_ENDS
/* The RS row's words carry the END split; a restart is FETCH time. */
enum { IRQN = RSTN, IRQT = T_RST, LEFT = OVRN, CALLS = LOST };
enum { S_START = T_START, S_DMA = T_DMA, S_FETCH = T_FETCH, S_RST = T_FETCH,
       S_OK = T_OK, S_OVR = T_OVR, S_END = T_END };
static struct {
    uint32_t row[WORDS];
    uint32_t state, mark, token, irq_run; /* receptions the interrupt ended since a call */
    bool following, irq_last; /* the last reception ended in the interrupt */
} bg_bound;
#else
enum { S_START = T_START, S_DMA = T_DMA, S_FETCH = T_FETCH, S_RST = T_RST,
       S_OK = T_OK, S_OVR = T_OVR, S_END = T_END };
static struct {
    uint32_t row[WORDS];
    uint32_t state, mark, token, dma_start;
    bool following;
} bg_bound;
#endif
#define B bg_bound

static bool dma(void) { return R.shared.stream.state == STREAM_DMA; }
/* The state's ticks since the last change, then the new state. */
static void change(uint32_t state, uint32_t now) {
    if(B.following) {
        uint32_t ticks = B.mark - now;
        B.row[B.state] += ticks;
        B.row[TOTAL] += ticks;
    }
    B.state = state;
    B.mark = now;
}
static bool reading(const struct kui_retail_gd *s) {
    return s->pending && (s->command == KUI_GD_PIOREAD || s->command == KUI_GD_DMAREAD);
}
/* A read the timeline is not following yet: follow it from the start of the
 * call that accepted it (this call, which is still running). One still
 * followed is closed first, and the new one followed from then. */
static void follow(uint32_t call_start, uint32_t now) {
    const struct kui_retail_gd *s = &R.shared.service;
    if(!reading(s) || (B.following && s->token == B.token)) return;
    bool replaced = B.following;
    if(replaced) change(B.state, now); /* its time ends where this one's starts */
    B.following = true;
    B.token = s->token;
    ++B.row[READS];
    B.state = dma() ? S_DMA : S_START;
    B.mark = replaced ? now : call_start;
}
uint32_t kui_bg_time_call_start(void);
__attribute__((noinline))
enum kui_sci_stream_result kui_sci_stream_fetch(uint32_t lba, uint32_t token_limit, bool polled) {
    const struct kui_sci_stream_state *st = &R.shared.stream;
    if(st->state == STREAM_DMA) return kui_bg_bound_inner_fetch(lba, token_limit, polled); /* BUSY */
    bool carry = st->state == STREAM_PAUSED && st->position == lba;
    uint32_t start = TCNT0;
    follow(kui_bg_time_call_start(), start);
#if KUI_BG_ENDS
    (void)carry;
    change(S_FETCH, start);
    enum kui_sci_stream_result result = kui_bg_bound_inner_fetch(lba, token_limit, polled);
    uint32_t now = TCNT0;
#else
    change(carry ? S_FETCH : S_RST, start);
    if(!carry && B.following) ++B.row[RSTN];
    enum kui_sci_stream_result result = kui_bg_bound_inner_fetch(lba, token_limit, polled);
    uint32_t now = TCNT0;
    if(dma()) B.dma_start = now;
#endif
    change(dma() ? S_DMA : st->state == STREAM_PAUSED ? S_OK : S_OVR, now);
    return result;
}
#if KUI_BG_ENDS
/* A reception that a poll or wait ended: well (PAUSED) or lost; and where:
 * a poll in the interrupt, or a GD call. */
static void ended(uint32_t now, bool interrupt) {
    B.irq_last = interrupt;
    B.irq_run += interrupt;
    change(R.shared.stream.state == STREAM_PAUSED ? S_OK : S_OVR, now);
}
#define ENDED(now, interrupt) ended(now, interrupt)
#else
/* A reception that a poll or wait ended: well (PAUSED) or lost. */
static void ended(uint32_t now) {
    bool well = R.shared.stream.state == STREAM_PAUSED;
    if(!well && B.following) {
        ++B.row[OVRN];
        B.row[LOST] += B.dma_start - now;
    }
    change(well ? S_OK : S_OVR, now);
}
#define ENDED(now, interrupt) ended(now)
#endif
__attribute__((noinline))
enum kui_sci_stream_result kui_sci_stream_poll(bool interrupt) {
    bool was = dma();
    enum kui_sci_stream_result result = kui_bg_bound_inner_poll(interrupt);
    if(was && !dma()) ENDED(TCNT0, interrupt);
    return result;
}
enum kui_sci_stream_result kui_sci_stream_wait(void) {
    bool was = dma();
    enum kui_sci_stream_result result = kui_bg_bound_inner_wait();
    if(was && !dma()) ENDED(TCNT0, false);
    return result;
}
/* The service's report: when the followed read stops being pending, its
 * timeline ends here. The card's idle time after its last block is END. */
void kui_retail_gd_progress(struct kui_retail_gd *s, uint32_t sectors, uint32_t error) {
    uint32_t was = s->pending;
    kui_bg_bound_inner_progress(s, sectors, error);
    if(was && !s->pending && B.following) { /* the service's one read is the followed one */
        uint32_t now = TCNT0;
#if KUI_BG_ENDS
        if(B.state == S_OK && B.irq_last) {
            ++B.row[IRQN];
            B.row[IRQT] += B.mark - now;
            B.row[LEFT] += B.irq_run;
        }
#endif
        if(B.state == S_OK) B.state = S_END; /* the idle since the last block is END */
        change(B.state, now);
        B.following = false; /* follow() sets the state when the next read starts */
    }
}
/* A GD call's end (bg_time.c): a read accepted with no fetch in its call is
 * followed from here; one no longer pending or replaced (an abort) ends. */
void kui_bg_bound_after(uint32_t now, uint32_t call_start) {
    const struct kui_retail_gd *s = &R.shared.service;
    if(B.following && (!reading(s) || s->token != B.token)) {
        change(B.state, now);
        B.following = false;
    }
#if KUI_BG_ENDS
    B.row[CALLS] += B.following;
    B.irq_run = 0;
#endif
    follow(call_start, now);
}
/* The return page's three rows (retail_resident.c), at the end. */
const uint32_t *kui_bg_bound_rows(void) { return B.row; }
