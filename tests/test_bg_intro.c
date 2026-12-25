/* SPDX-License-Identifier: GPL-3.0-only */
/* Host test of the intro recorder (src/experimental/bgtime/bg_intro.c,
 * docs/background-call-spec.md 4.4): a scripted TMU0, caller SR and
 * scheduler counts. Each field's count and its stop at the full value, a
 * call that crosses a bin's edge, skipped bins, more than the ring's length
 * skipped, TMU0 passing zero, the ring's wrap, the row's AT, MARK, NOW and
 * each bit of LV. Host-checked only: nothing of the console's clock. */
#define KUI_BG_INTRO_BINS 75
#include <assert.h>
#include <stdio.h>
#include "../src/experimental/bgtime/bg_intro.c"

struct kui_retail_async_region kui_retail_async_region;
volatile uint32_t kui_retail_hook_sr;
static uint32_t tcnt;
uint32_t bg_time_host_tcnt(void) { return tcnt; }
#define G (kui_retail_async_region.shared.service)
#define ST (kui_retail_async_region.engine.stats)
enum { BINS = KUI_BG_INTRO_BINS, BIN = 1u << 17 };

/* TMU0 counts down: time is the inverted count. */
static void at(uint32_t bin, uint32_t offset) { tcnt = ~(bin * BIN + offset); }
static uint32_t bin_now(void) { return ~tcnt >> 17; }
/* A GD call of `ticks`, entered at caller SR `sr`, ending now + ticks. */
static void call(uint32_t ticks, uint32_t sr) {
    uint32_t start = tcnt;
    kui_retail_hook_sr = sr;
    tcnt -= ticks;
    kui_bg_intro_after(tcnt, start);
}
static const uint32_t *ring(void) { return kui_bg_intro_ring(); }
static uint32_t pos(void) { return bg_intro.head[0]; }
static uint32_t word(void) { return ring()[pos()]; }
static uint32_t lv(void) { return bg_intro.head[3]; }
#define CC(w) ((w) >> 24)
#define BB(w) ((w) >> 16 & 0xffu)
#define II(w) ((w) >> 8 & 0xffu)
#define M(w) ((w) >> 4 & 15u)
#define RR(w) ((w) & 15u)

int main(void) {
    /* 1. The first call: more than BINS bins since the recorder's start,
     *    so the ring is cleared and AT goes round once, back to 0. */
    at(1000u, 100u);
    call(1024u, 0x40000000u);
    assert(pos() == 0u && word() == 0x02000000u);
    for(unsigned b = 1; b < BINS; ++b) assert(ring()[b] == 0u);
    /* 2. Blocks by calls and by the interrupt, halved, at the next call's
     *    end; time in calls adds up in the bin. */
    ST.call_blocks += 10u; ST.irq_blocks += 4u;
    call(512u, 0x40000000u);
    assert(word() == 0x03050200u);
    ST.call_blocks += 1u; ST.irq_blocks += 1u; /* 11 and 5: 5 and 2 */
    call(1u, 0x40000000u);
    assert(BB(word()) == 5u && II(word()) == 2u);
    /* 3. Long calls (over 3,125 ticks): M counts those entered with the
     *    mask 0 and BL clear; LV takes each one's level, bit 16 for BL. */
    call(3125u, 0u);                  /* not over 4 ms */
    assert(M(word()) == 0u && lv() == 0u);
    call(3126u, 0u);
    assert(M(word()) == 1u && lv() == 1u);
    call(3126u, 0x40000060u);         /* mask 6: a handler */
    assert(M(word()) == 1u && lv() == (1u | 1u << 6));
    call(3126u, 0x400000f0u);         /* mask 15 */
    assert(M(word()) == 1u && lv() == (1u | 1u << 6 | 1u << 15));
    call(3126u, 0x50000000u);         /* BL set, mask 0: not open */
    assert(M(word()) == 1u && lv() == (1u | 1u << 6 | 1u << 15 | 1u << 16));
    call(200u, 0x400000f0u);          /* short: no level */
    assert(lv() == (1u | 1u << 6 | 1u << 15 | 1u << 16));
    /* 4. Reads accepted: a new token pending with a read at a call's end. */
    G.pending = 1u; G.command = KUI_GD_DMAREAD; G.token = 7u;
    call(10u, 0u); assert(RR(word()) == 1u);
    call(10u, 0u); assert(RR(word()) == 1u);   /* the same read */
    G.token = 8u; G.command = KUI_GD_PIOREAD;
    call(10u, 0u); assert(RR(word()) == 2u);
    G.token = 9u; G.command = 19u;             /* not a read */
    call(10u, 0u); assert(RR(word()) == 2u);
    G.pending = 0u; G.command = KUI_GD_DMAREAD; G.token = 10u;
    call(10u, 0u); assert(RR(word()) == 2u);   /* not pending */
    /* 5. Each field stops at its full value. M and R in a fresh bin; then
     *    one call longer than a bin (it ends in the next, whole) for CC,
     *    with 600 blocks each way for BB and II. */
    at(bin_now() + 1u, 0u);
    for(unsigned n = 0; n < 20u; ++n) {
        G.pending = 1u; G.token = 100u + n;
        call(3126u, 0u);
    }
    assert(M(word()) == 15u && RR(word()) == 15u);
    ST.call_blocks += 600u; ST.irq_blocks += 600u;
    call(140000u, 0u);
    assert(CC(word()) == 0xffu && BB(word()) == 0xffu && II(word()) == 0xffu && M(word()) == 1u);
    G.pending = 0u;
    /* 6. A call that crosses a bin's edge belongs, whole, to the bin it ends
     *    in; the bin before keeps what it had. */
    uint32_t before = pos(), kept = word();
    at(bin_now() + 1u, 0u); tcnt += 300u;          /* 300 ticks before the edge */
    call(2048u, 0u);
    assert(pos() == before + 1u && ring()[before] == kept && word() == 0x04000000u);
    /* 7. Skipped bins are 0. */
    before = pos();
    at(bin_now() + 3u, 50u);
    call(512u, 0u);
    assert(pos() == before + 3u && ring()[before + 1u] == 0u && ring()[before + 2u] == 0u &&
           word() == 0x01000000u);
    /* 8. More than BINS bins skipped: every word cleared, AT goes round. */
    before = pos();
    at(bin_now() + 100u, 0u);
    call(512u, 0u);
    assert(pos() == before && word() == 0x01000000u);
    for(unsigned b = 0; b < BINS; ++b) assert(b == pos() || ring()[b] == 0u);
    /* 9. The ring wraps from BINS - 1 to 0. */
    while(pos() != BINS - 1u) { at(bin_now() + 1u, 0u); call(512u, 0u); }
    at(bin_now() + 1u, 0u); call(1536u, 0u);
    assert(pos() == 0u && word() == 0x03000000u && ring()[BINS - 1u] == 0x01000000u);
    /* 10. TMU0 passing zero (it reloads at 0xffffffff): the call's ticks and
     *     its bin are taken modulo 2^32. */
    tcnt = 1000u; call(100u, 0u);                  /* the last bin: 0x7fff */
    assert(bin_now() == 0x7fffu);
    before = pos();
    call(2048u, 0u);                              /* 900 -> 2^32 - 1148: bin 0 */
    assert(bin_now() == 0u && pos() == (before + 1u) % BINS && word() == 0x04000000u);
    /* 11. The row: AT, MARK copied from the timer's word 1, NOW from TMU0,
     *     LV. */
    kui_retail_async_region.vector400[1] = 0x12345678u;
    tcnt = 0x0abcdef0u;
    const uint32_t *row = kui_bg_intro_row();
    assert(row[0] == pos() && row[1] == 0x12345678u && row[2] == 0x0abcdef0u &&
           row[3] == (1u | 1u << 6 | 1u << 15 | 1u << 16));
    printf("BG_INTRO_HOST PASS: bins %u, at %u, lv %05x\n", (unsigned)BINS, (unsigned)row[0], (unsigned)row[3]);
    return 0;
}
