/* SPDX-License-Identifier: GPL-3.0-only */
/* Host test of the read-boundary timeline (src/experimental/bgtime/
 * bg_bound.c): a scripted TMU0, GD service, stream and reader functions, the
 * timeline's wrappers and its twelve words. Every followed tick must land in
 * exactly one state. Host-checked only: it says nothing of the console's
 * clock or of the reader's real timing. */
#include <assert.h>
#include <stdio.h>
#include "../src/experimental/bgtime/bg_bound.c"

struct kui_retail_async_region kui_retail_async_region;
static uint32_t tcnt, call_start;
uint32_t bg_time_host_tcnt(void) { return tcnt; }
uint32_t kui_bg_time_call_start(void) { return call_start; }
static void idle(uint32_t ticks) { tcnt -= ticks; }
#define S (kui_retail_async_region.shared.stream)
#define G (kui_retail_async_region.shared.service)
enum { CLOSED, PAUSED, DMA, LOST_STATE };

static uint32_t fetch_ticks, after_fetch = DMA;
enum kui_sci_stream_result kui_bg_bound_inner_fetch(uint32_t lba, uint32_t token_limit, bool polled) {
    (void)token_limit; (void)polled;
    if(S.state == DMA) return KUI_SCI_STREAM_BUSY;
    idle(fetch_ticks);
    S.state = after_fetch; S.position = lba;
    return KUI_SCI_STREAM_OK;
}
static uint32_t end_as = PAUSED;
enum kui_sci_stream_result kui_bg_bound_inner_poll(bool interrupt) {
    (void)interrupt;
    if(S.state != DMA) return KUI_SCI_STREAM_PENDING;
    S.state = end_as;
    if(end_as == PAUSED) ++S.position;
    return KUI_SCI_STREAM_OK;
}
enum kui_sci_stream_result kui_bg_bound_inner_wait(void) { return kui_bg_bound_inner_poll(false); }
void kui_bg_bound_inner_progress(struct kui_retail_gd *s, uint32_t sectors, uint32_t error) {
    (void)sectors; (void)error; s->pending = 0;
}
/* A GD call from start to end, with what it does inside. */
static void call(uint32_t ticks, void (*inside)(void)) {
    call_start = tcnt;
    if(inside) inside();
    idle(ticks);
    kui_bg_bound_after(tcnt, call_start);
}
static uint32_t next_token = 1;
static void request(void) { G.token = next_token++; G.command = KUI_GD_DMAREAD; G.pending = 1; }
static void request_fetch(void) { request(); idle(10); fetch_ticks = 40; (void)kui_sci_stream_fetch(S.position, 0, false); }
static const uint32_t *v;
static uint32_t sum(void) {
    return v[T_DMA] + v[T_FETCH] + v[T_RST] + v[T_START] + v[T_OK] + v[T_OVR] + v[T_END];
}

int main(void) {
    v = kui_bg_bound_rows();
    tcnt = 1000000u;
    /* 1. A read accepted in a call that also restarts the stream (the stream
     *    is closed): START 10 (the call's own work before the fetch), RST 40. */
    S.state = CLOSED;
    call(5, request_fetch);                       /* 1000000 -> 999945 */
    assert(v[READS] == 1u && v[T_START] == 10u && v[T_RST] == 40u && v[RSTN] == 1u);
    /* 2. The block on the wire 257, ended by the interrupt's poll: DMA 257+5
     *    (the call's tail and the wire), then OK until the next fetch (3). */
    idle(257); (void)kui_sci_stream_poll(true);   /* DMA since 999950: 262 */
    assert(v[T_DMA] == 5u + 257u);
    idle(3); fetch_ticks = 6;
    (void)kui_sci_stream_fetch(S.position, 0, false);  /* a carry */
    assert(v[T_OK] == 3u && v[T_FETCH] == 6u && v[RSTN] == 1u);
    /* 3. That block is lost (an overrun): LOST its DMA ticks, OVR until the
     *    restart, RST the restart. */
    idle(100); end_as = LOST_STATE; (void)kui_sci_stream_poll(true);
    assert(v[OVRN] == 1u && v[LOST] == 100u && v[T_DMA] == 362u);
    idle(20); end_as = PAUSED; fetch_ticks = 900;
    (void)kui_sci_stream_fetch(S.position, 0, false);
    assert(v[T_OVR] == 20u && v[T_RST] == 940u && v[RSTN] == 2u);
    /* 4. The last block ends in a call's wait; its check and copy (70) run
     *    before the service reports the read done: END 70. The read's
     *    followed ticks are exactly the sum of the states. */
    idle(257); (void)kui_sci_stream_wait();
    idle(70); kui_retail_gd_progress(&G, 1, 0);
    assert(v[T_END] == 70u && !bg_bound.following);
    assert(sum() == v[TOTAL] && v[TOTAL] == 1000000u - tcnt);
    /* 5. Time between reads is not followed. */
    uint32_t total = v[TOTAL];
    idle(5000); call(4, NULL);
    assert(v[TOTAL] == total && v[READS] == 1u);
    /* 6. A read accepted with no fetch in its call (its first fetch comes in
     *    the next interrupt): START runs from the accepting call's start. */
    uint32_t accepted = tcnt;
    call(8, request);
    idle(1200); fetch_ticks = 7;
    (void)kui_sci_stream_fetch(S.position, 0, false);   /* a carry: the stream was PAUSED there */
    assert(v[READS] == 2u && v[T_START] == 10u + 8u + 1200u && v[T_FETCH] == 13u);
    /* 7. A fetch while a block is on the wire changes nothing. */
    assert(kui_sci_stream_fetch(S.position, 0, false) == KUI_SCI_STREAM_BUSY);
    assert(v[T_FETCH] == 13u && v[RSTN] == 2u);
    /* 8. The read is aborted (a call ends with it no longer pending): its
     *    time ends at that call's end, in the state it was in (DMA). */
    idle(50); G.pending = 0; call(2, NULL);
    assert(!bg_bound.following && v[T_DMA] == 362u + 257u + 52u);
    assert(sum() == v[TOTAL] && v[TOTAL] - total == accepted - tcnt);
    /* 9. A read accepted while a block of the last one is on the wire, and
     *    TMU0 passing zero: DMA from the call's start. */
    tcnt = 30u; total = v[TOTAL];
    call(6, request);
    idle(200); (void)kui_sci_stream_poll(true);
    assert(v[T_DMA] == 362u + 257u + 52u + 206u);
    G.pending = 1; idle(1); kui_retail_gd_progress(&G, 1, 0);
    assert(v[T_END] == 71u && sum() == v[TOTAL] && v[TOTAL] - total == 207u);
    printf("BG_BOUND_HOST PASS: reads %u total %u dma %u fetch %u rst %u/%u lost %u/%u "
           "start %u ok %u ovr %u end %u\n",
           (unsigned)v[READS], (unsigned)v[TOTAL], (unsigned)v[T_DMA], (unsigned)v[T_FETCH], (unsigned)v[RSTN],
           (unsigned)v[T_RST], (unsigned)v[OVRN], (unsigned)v[LOST], (unsigned)v[T_START], (unsigned)v[T_OK],
           (unsigned)v[T_OVR], (unsigned)v[T_END]);
    return 0;
}
