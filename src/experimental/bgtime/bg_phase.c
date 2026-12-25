/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI reader phase breakdown by Michael Goers: a measuring module for the
 * read timer's control, SCI3 stage 1 (21 December 2026). Test only.
 *
 * It answers where the control's time per card block goes beyond the 514
 * bytes on the wire, and what its interrupt spends its time on, in raw TMU0
 * ticks on the return page (docs/bgphase-test.md). It reads TMU0 and never
 * writes a timer. Nothing here reads data for a game or changes what the
 * reader does: each function below calls the reader's own function of that
 * name and only reads the clock and the stream's state around it.
 *
 * How it is linked. Makefile.native-standalone-bgphase-test builds the read
 * timer's control (Makefile.native-standalone-bgtime-test, KUI_BG_RUN=0)
 * with KUI_BG_PHASE=1, and renames, each in the one object that defines it:
 *   sci3.o          kui_sci_stream_fetch, _poll, _wait, _take
 *   retail_cursor.o kui_retail_cursor_feed
 *   retail_async.o  kui_retail_sdk_sci_dispatch
 * Inside sci3.c, kui_sci_stream_wait and kui_sci_stream_stop call the renamed
 * poll and wait, so a wait is timed once, as a wait. With the SDK route
 * (KUI_NATIVE_SDK_SCI_ROUTE, required) every interrupt of the reader comes
 * through kui_retail_sdk_sci_dispatch; its own vector's entry
 * (kui_retail_async_irq, retail_resident.S) is built only without it.
 *
 * One block, as the control's delivery loop runs it (retail_async.c,
 * deliver_work): the fetch that finds the block's token and starts channel 1
 * (its DMA start), 514 bytes on the wire (329 us, 257 ticks), the overrun's
 * interrupt or a GD call's poll or wait that ends the reception (its end),
 * then at once the next block's fetch, and only then the check (take) and
 * copy (feed) of the block, while the next one is on the wire. Words, all
 * sums of ticks unless a count:
 *   CONT    blocks whose fetch carried on the stream (no CMD12/CMD18) from a
 *           block that ended well, within the same GD read
 *   CYCLE   for those, ticks from the last block's DMA start to this one's
 *   BETW    for those, ticks from the last block's end to this fetch's start
 *   FETCH   for those, ticks inside this fetch: the token search by
 *           programmed bytes and arming the channel
 *   FINN    receptions ended by a poll (an interrupt's or a call's), and
 *   FIN     ticks inside those polls (finish: the channel and SCI stopped,
 *           the module reset after its overrun, the fast setting again)
 *   IRQEND  of those, the ones ended in the interrupt, and
 *   IRQLAT  ticks from their DMA start to the start of that poll
 *   RSTN    fetches that started the stream afresh (CMD12, the card's idle
 *           wait, CMD18, its first token), and
 *   RST     ticks inside them
 *   WAITT   ticks inside a GD call's wait for a reception to end
 *   IRQN    interrupts (the SDK route's SCI events)
 *   TAKE    ticks checking blocks (bit order and CRC16)
 *   FEED    ticks copying blocks into the game's memory
 *   IRQOTH  ticks inside interrupts not inside any of the above
 *   IRQT    ticks inside interrupts
 * TMU0 counts down at 781,250 ticks a second; a difference is taken modulo
 * 2^32. Each wrapper reads TMU0 twice, about 1 us a block in all. */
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
/* The fetch and poll wrappers keep their own frames: inlined, they grow the
 * delivery loop's frame past the resident's stack check (304 bytes with its
 * margin). The other three are left to the compiler: kept apart, they cost
 * more bytes than the control has to spare. */
#define WRAPPER __attribute__((noinline))

/* sci3.c's stream states (its enum: CLOSED, PAUSED, DMA, LOST). */
enum { STREAM_PAUSED = 1, STREAM_DMA = 2 };

enum kui_sci_stream_result kui_bg_phase_inner_fetch(uint32_t lba, uint32_t token_limit, bool polled);
enum kui_sci_stream_result kui_bg_phase_inner_poll(bool interrupt);
enum kui_sci_stream_result kui_bg_phase_inner_wait(void);
const uint8_t *kui_bg_phase_inner_take(uint32_t lba, enum kui_sci_stream_result *result);
enum kui_game_result kui_bg_phase_inner_feed(struct kui_retail_cursor *c, const uint8_t block[512]);
uint32_t kui_bg_phase_inner_dispatch(uint32_t event);
uint32_t kui_retail_sdk_sci_dispatch(uint32_t event);
#if !KUI_NATIVE_SDK_SCI_ROUTE
#error "The phase breakdown times the interrupt at the SDK route's entry"
#endif
const uint32_t *kui_bg_phase_rows(void);

enum { CONT, CYCLE, BETW, FETCH, FINN, FIN, IRQEND, IRQLAT,
       RSTN, RST, WAITT, IRQN, TAKE, FEED, IRQOTH, IRQT, WORDS };
static struct {
    uint32_t row[WORDS];
    uint32_t dma_start, ended, ended_token, timed;
    bool started, ended_well, in_irq;
} bg_phase;
#define P bg_phase

static bool dma(void) { return R.shared.stream.state == STREAM_DMA; }
/* A reception ended at now: what the next fetch measures from. */
static void ended(uint32_t now) {
    P.ended = now;
    P.ended_token = R.shared.service.token;
    P.ended_well = P.started && R.shared.stream.state == STREAM_PAUSED;
    P.started = false;
}

WRAPPER enum kui_sci_stream_result kui_sci_stream_fetch(uint32_t lba, uint32_t token_limit, bool polled) {
    const struct kui_sci_stream_state *s = &R.shared.stream;
    bool was = s->state == STREAM_DMA;
    bool carry = s->state == STREAM_PAUSED && s->position == lba;
    uint32_t start = TCNT0;
    enum kui_sci_stream_result result = kui_bg_phase_inner_fetch(lba, token_limit, polled);
    uint32_t now = TCNT0;
    P.timed += start - now;
    if(was) return result; /* BUSY: nothing was started */
    if(!carry) {
        ++P.row[RSTN];
        P.row[RST] += start - now;
    }
    if(!dma()) { /* by programmed bytes, or not at all: no cycle to follow */
        P.started = P.ended_well = false;
        return result;
    }
    if(carry && P.ended_well && P.ended_token == R.shared.service.token) {
        ++P.row[CONT];
        P.row[CYCLE] += P.dma_start - now;
        P.row[BETW] += P.ended - start;
        P.row[FETCH] += start - now;
    }
    P.dma_start = now;
    P.started = true;
    P.ended_well = false;
    return result;
}
WRAPPER enum kui_sci_stream_result kui_sci_stream_poll(bool interrupt) {
    bool was = dma();
    uint32_t start = TCNT0;
    enum kui_sci_stream_result result = kui_bg_phase_inner_poll(interrupt);
    uint32_t now = TCNT0;
    P.timed += start - now;
    if(was && !dma()) {
        ++P.row[FINN];
        P.row[FIN] += start - now;
        if(P.in_irq && P.started) {
            ++P.row[IRQEND];
            P.row[IRQLAT] += P.dma_start - start;
        }
        ended(now);
    }
    return result;
}
enum kui_sci_stream_result kui_sci_stream_wait(void) {
    bool was = dma();
    uint32_t start = TCNT0;
    enum kui_sci_stream_result result = kui_bg_phase_inner_wait();
    uint32_t now = TCNT0;
    P.timed += start - now;
    P.row[WAITT] += start - now;
    if(was && !dma()) ended(now);
    return result;
}
const uint8_t *kui_sci_stream_take(uint32_t lba, enum kui_sci_stream_result *result) {
    uint32_t start = TCNT0;
    const uint8_t *block = kui_bg_phase_inner_take(lba, result);
    uint32_t ticks = start - TCNT0;
    P.timed += ticks;
    P.row[TAKE] += ticks;
    return block;
}
enum kui_game_result kui_retail_cursor_feed(struct kui_retail_cursor *c, const uint8_t block[512]) {
    uint32_t start = TCNT0;
    enum kui_game_result result = kui_bg_phase_inner_feed(c, block);
    uint32_t ticks = start - TCNT0;
    P.timed += ticks;
    P.row[FEED] += ticks;
    return result;
}
/* An interrupt: its ticks, and those not inside the phases above. It never
 * nests (interrupts stay masked inside it). */
uint32_t kui_retail_sdk_sci_dispatch(uint32_t event) {
    uint32_t timed = P.timed, start = TCNT0;
    P.in_irq = true;
    uint32_t result = kui_bg_phase_inner_dispatch(event);
    uint32_t ticks = start - TCNT0;
    P.in_irq = false;
    ++P.row[IRQN];
    P.row[IRQT] += ticks;
    P.row[IRQOTH] += ticks - (P.timed - timed);
    return result;
}
/* The return page's four rows (retail_resident.c), at the end. */
const uint32_t *kui_bg_phase_rows(void) { return P.row; }
