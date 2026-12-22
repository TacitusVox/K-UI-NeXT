/* SPDX-License-Identifier: GPL-3.0-only */
/* Host test of the read timer's arithmetic (src/experimental/bgtime/
 * bg_time.c): a scripted TMU0 and GD service, the timer's two entry points,
 * and its row. Built with -DKUI_BG_DIAG=1 it also checks the read-pattern
 * diagnostic's twelve words (docs/bgdiag-test.md). Host-checked only: it says
 * nothing of the console's clock. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/experimental/bgtime/bg_time.c"

struct kui_retail_async_region kui_retail_async_region;
static uint32_t tcnt;
uint32_t bg_time_host_tcr = 2u, bg_time_host_tcor = UINT32_C(0xffffffff);
uint32_t bg_time_host_tcnt(void) { return tcnt; }

/* What the inner call does to the service, and how long it takes. */
static void (*effect)(struct kui_retail_gd *);
static uint32_t inside;
void kui_bg_time_inner_call(uint32_t function) { (void)function; }
void kui_bg_time_inner_after(uint32_t function, int32_t result) {
    (void)function; (void)result;
    tcnt -= inside;
    if(effect) effect(&kui_retail_async_region.shared.service);
    ++kui_retail_async_region.shared.service.diag.calls;
}
static struct kui_retail_gd *gd(void) { return &kui_retail_async_region.shared.service; }
static void call(uint32_t ticks_inside, void (*what)(struct kui_retail_gd *)) {
    inside = ticks_inside; effect = what;
    kui_retail_async_call(0u);
    kui_retail_async_after(0u, 0);
}
static void idle(uint32_t ticks) { tcnt -= ticks; }
static uint32_t next_token = 1u, next_lba = 150u, next_count = 4u;
static void request_read(struct kui_retail_gd *s) {
    s->token = next_token++; s->command = KUI_GD_DMAREAD; s->pending = 1u; s->completed_bytes = 0u;
    s->lba = next_lba; s->count = next_count;
}
static void request_pio(struct kui_retail_gd *s) { request_read(s); s->command = KUI_GD_PIOREAD; }
static void request_toc(struct kui_retail_gd *s) {
    s->token = next_token++; s->command = 19u; s->pending = 1u;
}
static void nothing(struct kui_retail_gd *s) { (void)s; }
/* The reader finishes a read outside any call (its interrupt), through the
 * service's progress report. */
static void progress(struct kui_retail_gd *s, uint32_t sectors) {
    s->pending = 0u; s->completed_bytes = sectors * 2048u; s->diag.sectors_read += sectors;
}
#if KUI_BG_DIAG
void kui_bg_time_inner_progress(struct kui_retail_gd *s, uint32_t sectors, uint32_t error) {
    (void)error; progress(s, sectors);
}
static void finish(uint32_t sectors) { kui_retail_gd_progress(gd(), sectors, 0u); }
static uint32_t irq_ticks;
uint32_t kui_bg_time_inner_irq(void) { tcnt -= irq_ticks; return 1u; }
uint32_t kui_bg_time_inner_dispatch(uint32_t event) { tcnt -= irq_ticks; return event; }
#else
static void finish(uint32_t sectors) { progress(gd(), sectors); }
#endif
static const uint32_t *row(void) { return kui_bg_time_row(); }
enum { R_SECT, R_WAIT, R_CALL, R_TCR, R_MAXC };

#if KUI_BG_DIAG
static void read_at(uint32_t lba, uint32_t count) { next_lba = lba; next_count = count; }
/* A read the reader finishes inside the call that accepts it. */
static void request_done(struct kui_retail_gd *s) { request_read(s); kui_retail_gd_progress(s, s->count, 0u); }
static void diag_cases(void) {
    const uint32_t *v = kui_bg_diag_rows();
    memset(&d, 0, sizeof d);
    tcnt = 1000000u;
    /* A. The first read: never sequential, no idle before it. BUSY runs from
     *    its REQUEST's start to the progress report's done; LAG from done to
     *    the end of the call that finds it. */
    read_at(100u, 8u); call(20, request_read);      /* 1000000 -> 999980 */
    idle(300); finish(8); idle(50);                 /* done at 999680 */
    call(5, nothing);                               /* ends 999625 */
    assert(v[READS] == 1u && v[SEQ] == 0u && v[MAXSECT] == 8u);
    assert(v[BUSY] == 320u && v[LAG] == 55u && v[HIDE] == 0u && v[NOSTAMP] == 0u);
    /* B. A sequential read of 32 after 1000 idle ticks: its idle runs from
     *    the last done (999680) to its REQUEST's start (998625), 1055; it
     *    hides the lesser of that and its BUSY (620), and with 16 sectors of
     *    read-ahead 16/32 of that. */
    idle(1000); read_at(108u, 32u); call(20, request_read);
    idle(600); finish(32); call(4, nothing);        /* done 998005, ends 998001 */
    assert(v[READS] == 2u && v[SEQ] == 1u && v[SEQSECT] == 32u && v[MAXSECT] == 32u);
    assert(v[BUSY] == 320u + 620u && v[LAG] == 55u + 4u);
    assert(v[HIDE] == 620u && v[HIDE16] == 310u);
    /* C. A sequential read straight after: idle 4 hides only 4. */
    read_at(140u, 4u); call(10, request_read);      /* 998001 -> 997991 */
    idle(200); finish(4); call(3, nothing);         /* done 997791 */
    assert(v[SEQ] == 2u && v[SEQSECT] == 36u && v[BUSY] == 940u + 210u && v[LAG] == 62u);
    assert(v[HIDE] == 624u && v[HIDE16] == 314u);
    /* D. A read elsewhere, done inside the call that accepts it: opened and
     *    closed at that call's end, BUSY the call, LAG 0. */
    read_at(5000u, 2u); call(15, request_done);     /* 997788 -> 997773 */
    assert(v[READS] == 4u && v[SEQ] == 2u && v[BUSY] == 1150u + 15u && v[LAG] == 62u);
    /* E. A sequential read that stops being pending with no progress report
     *    (an abort): done is the end of that call, and NOSTAMP counts it. */
    read_at(5002u, 2u); call(10, request_read);     /* 997773 -> 997763 */
    idle(100); gd()->pending = 0u; call(5, nothing);  /* ends 997658 */
    assert(v[READS] == 5u && v[SEQ] == 3u && v[SEQSECT] == 38u && v[NOSTAMP] == 1u);
    assert(v[BUSY] == 1165u + 115u && v[LAG] == 62u && v[HIDE] == 624u);
    /* F. A non-read command opens nothing. */
    call(4, request_toc); idle(50); gd()->pending = 0u; call(4, nothing);
    assert(v[READS] == 5u && v[BUSY] == 1280u);
    /* G. A new read accepted while the game still saw the last one pending:
     *    the last closes at that call's end with its stamped done; the new
     *    one's idle runs from that done. */
    uint32_t t0 = tcnt;
    read_at(9000u, 4u); call(6, request_read);
    idle(100); finish(4); uint32_t done = tcnt;
    idle(40); read_at(9004u, 20u); uint32_t t1 = tcnt; call(8, request_read);
    assert(v[READS] == 7u && v[SEQ] == 4u && v[SEQSECT] == 58u && v[MAXSECT] == 32u);
    assert(v[BUSY] == 1280u + (t0 - done) && v[LAG] == 62u + (done - (t1 - 8u)));
    idle(500); finish(20); call(2, nothing);        /* busy 508; idle 40 hides 40 */
    assert(v[BUSY] == 1280u + (t0 - done) + 508u && v[HIDE] == 624u + 40u);
    assert(v[HIDE16] == 314u + 40u * 16u / 20u);
    /* H. The interrupt by either entry: ticks, count, longest. */
    irq_ticks = 7u; (void)kui_retail_async_irq();
    irq_ticks = 11u; assert(kui_retail_sdk_sci_dispatch(42u) == 42u);
    assert(v[IRQT] == 18u && v[IRQN] == 2u && v[IRQMAX] == 11u);
    /* I. TMU0 passing zero inside a read. */
    tcnt = 100u; read_at(9024u, 4u); call(10, request_read);
    idle(300); finish(4); call(1, nothing);         /* busy 310 mod 2^32 */
    assert(v[BUSY] == 1280u + (t0 - done) + 508u + 310u && v[SEQ] == 5u);
    printf("BG_DIAG_HOST PASS: reads %u seq %u seqsect %u busy %u lag %u hide %u hide16 %u irq %u/%u/%u nostamp %u\n",
        (unsigned)v[READS], (unsigned)v[SEQ], (unsigned)v[SEQSECT], (unsigned)v[BUSY], (unsigned)v[LAG],
        (unsigned)v[HIDE], (unsigned)v[HIDE16], (unsigned)v[IRQT], (unsigned)v[IRQN], (unsigned)v[IRQMAX],
        (unsigned)v[NOSTAMP]);
}
#endif

int main(void) {
    tcnt = 5000000u;
    /* 1. Nothing pending: calls are timed, nothing waits. */
    call(10, nothing); idle(1000); call(12, nothing);
    assert(row()[R_CALL] == 22u && row()[R_WAIT] == 0u);
    /* 2. One read: from the end of its REQUEST to the end of the CHECK that
     *    finds it done. */
    idle(500); call(30, request_read);      /* ends: pending, mark */
    idle(700); call(5, nothing);            /* still pending: +5+700 */
    idle(400); finish(16); idle(300);       /* done in the interrupt */
    call(7, nothing);                       /* the game learns here: +700+7 */
    assert(row()[R_WAIT] == 705u + 707u);
    assert(row()[R_SECT] == 16u);
    assert(row()[R_CALL] == 22u + 30u + 5u + 7u);
    /* 3. A call after that adds no wait. */
    idle(900); call(3, nothing);
    assert(row()[R_WAIT] == 1412u);
    /* 4. A non-read command is not a read: no wait. */
    call(4, request_toc); idle(250); gd()->pending = 0u; call(4, nothing);
    assert(row()[R_WAIT] == 1412u);
    /* 5. A PIO read counts as a read. */
    call(4, request_pio); idle(100); finish(1); call(6, nothing);
    assert(row()[R_WAIT] == 1412u + 106u);
    /* 6. TMU0 passes zero during a read (it counts down and reloads at
     *    0xffffffff): the differences are taken modulo 2^32. */
    tcnt = 200u;
    call(50, request_read);                 /* ends at 150 */
    idle(400); finish(4); call(10, nothing); /* 150 - 410 mod 2^32 = 410 */
    assert(row()[R_WAIT] == 1518u + 410u);
    /* 7. A new read accepted by a call while the last one was still seen
     *    pending: the old one's wait ends there, the new one's starts. */
    call(5, request_read); idle(100);
    finish(2); call(8, request_read);       /* the game never saw it end */
    idle(200); finish(2); call(9, nothing);
    assert(row()[R_WAIT] == 1928u + 108u + 209u);
    /* 8. The row's TCR is TCR0 at the end. */
    bg_time_host_tcr = 0x0102u;
    assert(row()[R_TCR] == 0x0102u);
    uint32_t calls = 2u + 3u + 1u + 2u + 2u + 2u + 3u;
    assert(gd()->diag.calls == calls);
#if KUI_BG_MAXC
    /* 9. The row's fifth word is the longest call: 50 ticks (case 6, across
     *    TMU0's zero). A shorter call leaves it; a longer one, also across
     *    zero, raises it; it never shrinks. */
    assert(row()[R_MAXC] == 50u);
    call(49, nothing); assert(row()[R_MAXC] == 50u);
    tcnt = 30u; call(6251, nothing); assert(row()[R_MAXC] == 6251u);
    call(1, nothing); assert(row()[R_MAXC] == 6251u);
    calls += 3u;
    assert(gd()->diag.calls == calls);
#endif
    printf("BG_TIME_HOST PASS: sect %u wait %u call %u calls %u\n",
        (unsigned)row()[R_SECT], (unsigned)row()[R_WAIT], (unsigned)row()[R_CALL], (unsigned)calls);
#if KUI_BG_MAXC
    printf("BG_TIME_HOST MAXC PASS: longest %u\n", (unsigned)row()[R_MAXC]);
#endif
#if KUI_BG_DIAG
    diag_cases();
#endif
    return 0;
}
