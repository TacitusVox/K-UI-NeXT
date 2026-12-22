/* SPDX-License-Identifier: GPL-3.0-only */
/* Host test of the frame row (KUI_BG_FRAME in src/experimental/bgtime/
 * bg_bound.c): a scripted TMU0 and scanline counter, and GD calls of given
 * lengths. Every call counts, followed or not. A call during which the
 * scanline counter wrapped, or one longer than 13,000 ticks, passed a
 * vertical blank (VBX); OVER4 and OVER8 count calls longer than 3,125 and
 * 6,250 ticks; MAXC is the longest call. Host-checked only: it says nothing
 * of the console's clock, its scanline counter or real timing. */
#define KUI_BG_FRAME 1
#include <assert.h>
#include <stdio.h>
#include "../src/experimental/bgtime/bg_bound.c"

struct kui_retail_async_region kui_retail_async_region;
static uint32_t tcnt, line, call_start, call_line;
uint32_t bg_time_host_tcnt(void) { return tcnt; }
uint32_t bg_time_host_line(void) { return line; }
uint32_t kui_bg_time_call_start(void) { return call_start; }
uint32_t kui_bg_time_call_line(void) { return call_line; }
#define S (kui_retail_async_region.shared.stream)
#define G (kui_retail_async_region.shared.service)
enum { CLOSED, PAUSED, DMA };

enum kui_sci_stream_result kui_bg_bound_inner_fetch(uint32_t lba, uint32_t token_limit, bool polled) {
    (void)token_limit; (void)polled;
    if(S.state == DMA) return KUI_SCI_STREAM_BUSY;
    tcnt -= 40u;
    S.state = DMA; S.position = lba;
    return KUI_SCI_STREAM_OK;
}
enum kui_sci_stream_result kui_bg_bound_inner_poll(bool interrupt) {
    (void)interrupt;
    if(S.state != DMA) return KUI_SCI_STREAM_PENDING;
    S.state = PAUSED; ++S.position;
    return KUI_SCI_STREAM_OK;
}
enum kui_sci_stream_result kui_bg_bound_inner_wait(void) { return kui_bg_bound_inner_poll(false); }
void kui_bg_bound_inner_progress(struct kui_retail_gd *s, uint32_t sectors, uint32_t error) {
    (void)sectors; (void)error; s->pending = 0;
}
/* A GD call that starts at scanline from and lasts ticks, ending at
 * scanline to (the test gives both: it does not model the counter). */
static void call(uint32_t from, uint32_t ticks, uint32_t to) {
    call_start = tcnt; call_line = line = from;
    tcnt -= ticks; line = to;
    kui_bg_bound_after(tcnt, call_start);
}
static const uint32_t *v;
static void expect(uint32_t vbx, uint32_t over4, uint32_t over8, uint32_t maxc) {
    assert(v[VBX] == vbx && v[OVER4] == over4 && v[OVER8] == over8 && v[MAXC] == maxc);
}

int main(void) {
    v = kui_bg_bound_rows();
    tcnt = 5u; /* the timer wraps during the first call: differences are modulo 2^32 */
    /* 1. A short call within one frame: no count; MAXC is its length. */
    call(100, 200, 112);
    expect(0, 0, 0, 200);
    /* 2. The scanline counter wraps (a vertical blank passed) in a short
     *    call. */
    call(520, 300, 4);
    expect(1, 0, 0, 300);
    /* 3. Exactly 4 ms and exactly 8 ms are not over; one tick more is. */
    call(10, 3125, 140); call(10, 3126, 140);
    expect(1, 1, 0, 3126);
    call(10, 6250, 260); call(10, 6251, 260);
    expect(1, 3, 1, 6251);
    /* 4. A call longer than 13,000 ticks passed a vertical blank even if it
     *    ends at a later scanline than it started; 13,000 itself does not
     *    count without a wrap. */
    call(10, 13000, 520);
    expect(1, 4, 2, 13000);
    call(10, 13001, 30);
    expect(2, 5, 3, 13001);
    /* 5. A wrap and a long call count once. */
    call(400, 20000, 100);
    expect(3, 6, 4, 20000);
    /* 6. A same-scanline end without a wrap: no vertical blank. */
    call(200, 50, 200);
    expect(3, 6, 4, 20000);
    /* 7. Calls while a read is followed count the same: a read accepted
     *    with a fetch in a 7,000-tick call that wraps. The read timeline
     *    still follows it from the call's start. */
    S.state = CLOSED;
    call_start = tcnt; call_line = line = 500;
    G.token = 1; G.command = KUI_GD_DMAREAD; G.pending = 1;
    tcnt -= 10u; (void)kui_sci_stream_fetch(S.position, 0, false);
    tcnt -= 6950u; line = 20;
    kui_bg_bound_after(tcnt, call_start);
    expect(4, 7, 5, 20000);
    assert(v[READS] == 1u && v[T_START] == 10u && v[T_FETCH] == 40u && bg_bound.following);
    printf("BG_FRAME_HOST PASS: vbx %u over4 %u over8 %u maxc %u reads %u\n",
           (unsigned)v[VBX], (unsigned)v[OVER4], (unsigned)v[OVER8], (unsigned)v[MAXC], (unsigned)v[READS]);
    return 0;
}
