/* SPDX-License-Identifier: GPL-3.0-only */
/* Host test of the read timer's arithmetic (src/experimental/bgtime/
 * bg_time.c): a scripted TMU0 and GD service, the timer's two entry points,
 * and its row. Host-checked only: it says nothing of the console's clock. */
#include <assert.h>
#include <stdio.h>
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
static uint32_t next_token = 1u;
static void request_read(struct kui_retail_gd *s) {
    s->token = next_token++; s->command = KUI_GD_DMAREAD; s->pending = 1u; s->completed_bytes = 0u;
}
static void request_pio(struct kui_retail_gd *s) { request_read(s); s->command = KUI_GD_PIOREAD; }
static void request_toc(struct kui_retail_gd *s) {
    s->token = next_token++; s->command = 19u; s->pending = 1u;
}
static void nothing(struct kui_retail_gd *s) { (void)s; }
/* The reader finishes a read outside any call (its interrupt). */
static void finish(uint32_t sectors) {
    gd()->pending = 0u; gd()->completed_bytes = sectors * 2048u; gd()->diag.sectors_read += sectors;
}
static const uint32_t *row(void) { return kui_bg_time_row(); }
enum { R_SECT, R_WAIT, R_CALL, R_TCR };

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
    printf("BG_TIME_HOST PASS: sect %u wait %u call %u calls %u\n",
        (unsigned)row()[R_SECT], (unsigned)row()[R_WAIT], (unsigned)row()[R_CALL], (unsigned)calls);
    return 0;
}
