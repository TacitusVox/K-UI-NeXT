/* SPDX-License-Identifier: GPL-3.0-only */
/* Host test of the END split (KUI_BG_ENDS in src/experimental/bgtime/
 * bg_bound.c): the same scripted TMU0, GD service and stream as
 * tests/test_bg_bound.c. Every followed tick must land in exactly one of the
 * six states; END is split by where the read's last reception ended. Host-
 * checked only: it says nothing of the console's clock or real timing. */
#define KUI_BG_ENDS 1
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

static uint32_t fetch_ticks;
enum kui_sci_stream_result kui_bg_bound_inner_fetch(uint32_t lba, uint32_t token_limit, bool polled) {
    (void)token_limit; (void)polled;
    if(S.state == DMA) return KUI_SCI_STREAM_BUSY;
    idle(fetch_ticks);
    S.state = DMA; S.position = lba;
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
static void report(void) { idle(30); kui_retail_gd_progress(&G, 1, 0); }
/* A block on the wire (257), ended by the interrupt's poll or a call's wait,
 * then the next one carried on (fetch 6) unless it was the last. */
static void block(bool interrupt, bool last) {
    idle(257);
    if(interrupt) (void)kui_sci_stream_poll(true);
    else (void)kui_sci_stream_wait();
    if(!last) { idle(3); fetch_ticks = 6; (void)kui_sci_stream_fetch(S.position, 0, false); }
}
static void two_by_interrupt(void) { block(true, false); block(true, false); }
static void last_in_call(void) { block(false, true); report(); }
static const uint32_t *v;
static uint32_t sum(void) {
    return v[T_DMA] + v[T_FETCH] + v[T_START] + v[T_OK] + v[T_OVR] + v[T_END];
}

int main(void) {
    v = kui_bg_bound_rows();
    tcnt = 1000000u;
    /* 1. A read accepted in a call that starts the stream afresh: START 10,
     *    and the restart (40) is FETCH time; no restart count. The call ends
     *    with the read followed: CALLS 1. */
    S.state = CLOSED;
    call(5, request_fetch);
    assert(v[READS] == 1u && v[T_START] == 10u && v[T_FETCH] == 40u && v[IRQN] == 0u && v[CALLS] == 1u);
    /* 2. Three blocks by the interrupt, a GD call (it ends while the read is
     *    followed: CALLS 2, and the count of the interrupt's receptions
     *    starts again), then two more by the interrupt, the last of the
     *    read. The game's next call comes 3000 ticks later and reports it:
     *    END 3000 + 30, all of it IRQT; LEFT 2. */
    block(true, false); two_by_interrupt();
    call(20, NULL);
    assert(v[CALLS] == 2u);
    block(true, false); block(true, true);
    idle(3000); call(4, report);
    assert(v[T_END] == 3030u && v[IRQN] == 1u && v[IRQT] == 3030u && v[LEFT] == 2u);
    assert(v[CALLS] == 2u && !bg_bound.following); /* the reporting call no longer follows */
    assert(sum() == v[TOTAL] && v[TOTAL] == 1000000u - tcnt - 4u);
    /* 3. A read whose last block ends in a call's wait: END 30, not split. */
    uint32_t total = v[TOTAL];
    idle(5000); /* between reads: not followed */
    call(8, request_fetch);
    block(true, false);
    idle(100); call(9, last_in_call);
    assert(v[READS] == 2u && v[T_END] == 3060u && v[IRQN] == 1u && v[IRQT] == 3030u && v[LEFT] == 2u);
    assert(v[CALLS] == 3u); /* the accepting call; not the reporting one */
    assert(sum() == v[TOTAL] && v[TOTAL] - total == 10u + 40u + 8u + 257u + 3u + 6u + 100u + 257u + 30u);
    /* 4. A lost block in the interrupt: OVR until the restart (FETCH), no
     *    lost-block count; the read then ends by the interrupt with one
     *    reception since the last call, and the next call reports it. */
    total = v[TOTAL];
    call(8, request_fetch);
    idle(100); end_as = LOST_STATE; (void)kui_sci_stream_poll(true);
    idle(20); end_as = PAUSED; fetch_ticks = 900; (void)kui_sci_stream_fetch(S.position, 0, false);
    assert(v[T_OVR] == 20u && v[T_FETCH] == 40u + 4u * 6u + 40u + 6u + 40u + 900u);
    call(3, NULL);
    block(true, true);
    idle(500); call(2, report);
    assert(v[IRQN] == 2u && v[IRQT] == 3030u + 530u && v[LEFT] == 3u && v[CALLS] == 5u);
    assert(sum() == v[TOTAL]);
    printf("BG_ENDS_HOST PASS: reads %u total %u end %u irqn %u irqt %u left %u calls %u\n",
           (unsigned)v[READS], (unsigned)v[TOTAL], (unsigned)v[T_END], (unsigned)v[IRQN], (unsigned)v[IRQT],
           (unsigned)v[LEFT], (unsigned)v[CALLS]);
    (void)total;
    return 0;
}
