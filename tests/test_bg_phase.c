/* SPDX-License-Identifier: GPL-3.0-only */
/* Host test of the phase breakdown's arithmetic (src/experimental/bgtime/
 * bg_phase.c): a scripted TMU0, stream state and reader functions, the
 * breakdown's six wrappers, and its sixteen words. Host-checked only: it says
 * nothing of the console's clock or of the reader's real timing. */
#include <assert.h>
#include <stdio.h>
#include "../src/experimental/bgtime/bg_phase.c"

struct kui_retail_async_region kui_retail_async_region;
static uint32_t tcnt;
uint32_t bg_time_host_tcnt(void) { return tcnt; }
static void idle(uint32_t ticks) { tcnt -= ticks; }
#define S (kui_retail_async_region.shared.stream)
enum { CLOSED, PAUSED, DMA, LOST };

/* The reader, scripted: how long each function takes and what it leaves. */
static uint32_t fetch_ticks, poll_ticks, wait_ticks, take_ticks, feed_ticks;
static uint32_t after_fetch = DMA, after_end = PAUSED;
enum kui_sci_stream_result kui_bg_phase_inner_fetch(uint32_t lba, uint32_t token_limit, bool polled) {
    (void)token_limit; (void)polled;
    if(S.state == DMA) return KUI_SCI_STREAM_BUSY;
    idle(fetch_ticks);
    S.state = after_fetch; S.position = lba;
    return KUI_SCI_STREAM_OK;
}
static bool done_on_wire;
enum kui_sci_stream_result kui_bg_phase_inner_poll(bool interrupt) {
    (void)interrupt;
    idle(poll_ticks);
    if(S.state != DMA || !done_on_wire) return KUI_SCI_STREAM_PENDING;
    S.state = after_end;
    if(after_end == PAUSED) ++S.position;
    return after_end == PAUSED ? KUI_SCI_STREAM_OK : KUI_SCI_STREAM_OVERRUN;
}
enum kui_sci_stream_result kui_bg_phase_inner_wait(void) {
    idle(wait_ticks);
    done_on_wire = true;
    return kui_bg_phase_inner_poll(false);
}
static const uint8_t block[512];
const uint8_t *kui_bg_phase_inner_take(uint32_t lba, enum kui_sci_stream_result *result) {
    (void)lba; idle(take_ticks); *result = KUI_SCI_STREAM_OK; return block;
}
enum kui_game_result kui_bg_phase_inner_feed(struct kui_retail_cursor *c, const uint8_t b[512]) {
    (void)b; idle(feed_ticks); ++c->done; return KUI_GAME_OK;
}
/* The interrupt as the delivery loop runs it: end the block, start the
 * next, check and copy the one that ended. */
static uint32_t irq_entry = 3, irq_loop = 2;
static struct kui_retail_cursor cursor;
uint32_t kui_bg_phase_inner_dispatch(uint32_t event) {
    idle(irq_entry);
    if(kui_sci_stream_poll(true) == KUI_SCI_STREAM_OK) {
        idle(irq_loop);
        (void)kui_sci_stream_fetch(S.position, 0, false);
        enum kui_sci_stream_result r;
        (void)kui_retail_cursor_feed(&cursor, kui_sci_stream_take(S.position - 1u, &r));
    }
    return event;
}
static const uint32_t *v;

int main(void) {
    v = kui_bg_phase_rows();
    tcnt = 1000000u;
    /* 1. A fresh start (CMD12/CMD18 and the first token): a restart. */
    fetch_ticks = 900; S.state = CLOSED;
    assert(kui_sci_stream_fetch(100, 0, false) == KUI_SCI_STREAM_OK); /* DMA from 999100 */
    assert(v[RSTN] == 1u && v[RST] == 900u && v[CONT] == 0u);
    /* 2. The block ends on the wire at 257 ticks; the interrupt comes 40 ticks
     *    later, ends it (poll 12), starts the next (loop 2, fetch 30), then
     *    checks (25) and copies (8). */
    idle(257 + 40); done_on_wire = true; poll_ticks = 12; fetch_ticks = 30; take_ticks = 25; feed_ticks = 8;
    assert(kui_retail_sdk_sci_dispatch(0x4e0u) == 0x4e0u);
    /* poll starts at 999100-297-3 = 998800 and ends at 998788; the fetch starts at 998786 and
     * ends at 998756: CYCLE 999100-998756 = 344 = 257+40+3+12+2+30. */
    assert(v[FINN] == 1u && v[FIN] == 12u && v[IRQEND] == 1u && v[IRQLAT] == 300u);
    assert(v[CONT] == 1u && v[CYCLE] == 344u && v[BETW] == 2u && v[FETCH] == 30u);
    assert(v[TAKE] == 25u && v[FEED] == 8u);
    assert(v[IRQN] == 1u && v[IRQT] == 3u + 12u + 2u + 30u + 25u + 8u && v[IRQOTH] == 5u);
    /* 3. The next block ends in a GD call's wait (60 ticks); the call fetches
     *    the next at once (fetch 28): a carry, BETW 0. */
    wait_ticks = 60; poll_ticks = 1; done_on_wire = false;
    uint32_t t0 = tcnt; /* 998723: after take and feed */
    t0 += 25u + 8u;     /* the DMA started at the fetch's end, 998756 */
    (void)kui_sci_stream_wait();
    fetch_ticks = 28;
    (void)kui_sci_stream_fetch(S.position, 0, false);
    assert(v[WAITT] == 61u && v[CONT] == 2u && v[CYCLE] == 344u + (t0 - tcnt) && v[BETW] == 2u);
    assert(v[FETCH] == 58u && v[FINN] == 1u && v[IRQEND] == 1u);
    /* 4. A fetch while a block is on the wire is BUSY: nothing counted. */
    assert(kui_sci_stream_fetch(S.position, 0, false) == KUI_SCI_STREAM_BUSY);
    assert(v[CONT] == 2u && v[RSTN] == 1u);
    /* 5. An overrun: the block ends LOST; the next fetch restarts. */
    after_end = LOST; done_on_wire = true; poll_ticks = 5;
    (void)kui_sci_stream_poll(false);
    assert(v[FINN] == 2u && v[FIN] == 17u && v[IRQEND] == 1u);
    fetch_ticks = 1500; after_end = PAUSED;
    (void)kui_sci_stream_fetch(S.position, 0, false);
    assert(v[RSTN] == 2u && v[RST] == 2400u && v[CONT] == 2u);
    /* 6. A carry into the next GD read (the service's token changed between
     *    the block's end and the fetch): a carry, but not this read's cycle. */
    (void)kui_sci_stream_poll(false);
    ++kui_retail_async_region.shared.service.token;
    idle(5000); fetch_ticks = 20;
    (void)kui_sci_stream_fetch(S.position, 0, false);
    assert(v[CONT] == 2u && v[RSTN] == 2u && v[BETW] == 2u);
    /* 7. A fetch that read its block by programmed bytes starts no DMA: the
     *    carry after it has no cycle to measure. */
    (void)kui_sci_stream_poll(false);
    after_fetch = PAUSED;
    (void)kui_sci_stream_fetch(S.position, 0, true);
    after_fetch = DMA;
    (void)kui_sci_stream_fetch(S.position, 0, false);
    assert(v[CONT] == 2u && v[RSTN] == 2u);
    /* 8. TMU0 passing zero inside a cycle: the DMA starts at 100, 300 ticks
     *    on the wire, poll 5, fetch 20: CYCLE 325 modulo 2^32. */
    (void)kui_sci_stream_poll(false);
    (void)kui_sci_stream_fetch(S.position, 0, false);
    assert(v[CONT] == 3u);
    uint32_t cycle = v[CYCLE], betw = v[BETW];
    tcnt = 100u; bg_phase.dma_start = 100u;
    idle(300); (void)kui_sci_stream_poll(false);
    (void)kui_sci_stream_fetch(S.position, 0, false);
    assert(v[CONT] == 4u && v[CYCLE] - cycle == 325u && v[BETW] == betw);
    printf("BG_PHASE_HOST PASS: cont %u cycle %u betw %u fetch %u fin %u/%u irq-end %u lat %u rst %u/%u "
           "wait %u irq %u take %u feed %u irq-other %u irq-ticks %u\n",
           (unsigned)v[CONT], (unsigned)v[CYCLE], (unsigned)v[BETW], (unsigned)v[FETCH], (unsigned)v[FINN],
           (unsigned)v[FIN], (unsigned)v[IRQEND], (unsigned)v[IRQLAT], (unsigned)v[RSTN], (unsigned)v[RST],
           (unsigned)v[WAITT], (unsigned)v[IRQN], (unsigned)v[TAKE], (unsigned)v[FEED], (unsigned)v[IRQOTH],
           (unsigned)v[IRQT]);
    return 0;
}
