/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI read timer by Michael Goers: a measuring module for the run reader
 * and its control (21 December 2026). Test only.
 *
 * It answers, in raw numbers on the return page, how long the game waits for
 * its reads and how much of the game's processor the reader takes. It reads
 * the game's TMU0 counter and never writes a timer. Nothing here reads data
 * for a game or changes what the reader does.
 *
 * How it is linked. Makefile.native-standalone-bgtime-test builds the run
 * reader (KUI_BG_RUN=1) or its control, SCI3 stage 1 (KUI_BG_RUN=0), and
 * renames two public functions in retail_async.c's object, so that the
 * functions below sit in front of them:
 *   kui_retail_async_call        a GD call's start;
 *   kui_retail_async_after       its end.
 * The return page asks for the timer's row in place of its last row
 * (retail_resident.c, under KUI_BG_TIME). Makefile.native-standalone-bgdiag-
 * test (the control only, KUI_BG_DIAG) renames three more, for the
 * read-pattern diagnostic below:
 *   kui_retail_async_irq         the reader's interrupt, by its own vector;
 *   kui_retail_sdk_sci_dispatch  the same, by the game's SDK route;
 *   kui_retail_gd_progress       the service's progress report (retail_gd.c).
 * Inside retail_async.c the SDK route calls the renamed interrupt, so one
 * interrupt is timed once. Makefile.native-standalone-bgbound-test (the
 * control only, KUI_BG_BOUND) adds the read-boundary timeline of bg_bound.c,
 * told of each call's end here. With the renames gone the reader is the
 * same reader again.
 *
 * The clock. TMU0 as the game's SDK runs it: counting down from 0xffffffff
 * at Pck/64, 781,250 ticks a second, 1.28 us a tick (include/kui/
 * toy_pilot_clock.h). TCR0 and TCOR0 are shown as read at the end, so the
 * page itself says whether that held. A difference is taken modulo 2^32.
 *
 * What is timed. A GD call from the reader's start of it to its end: the
 * processor time the reader takes from the game in calls (CALL). A read
 * (PIOREAD or DMAREAD) from the end of the call that accepted it to the end
 * of the first call at which it is no longer pending, or at which another
 * read has taken its place: the time the game waits for that read (WAIT).
 * The diagnostic adds the interrupt, from its entry to its return. GD calls
 * and the interrupt run with interrupts masked and never nest, so one start
 * time each is enough. */
#include <stdint.h>
#include <stdbool.h>
#include "kui/gd_service.h"
#include "retail_async.h"

void kui_bg_time_inner_call(uint32_t function);
void kui_bg_time_inner_after(uint32_t function, int32_t result);
void kui_retail_async_call(uint32_t function);
void kui_retail_async_after(uint32_t function, int32_t result);
const uint32_t *kui_bg_time_row(void);

#ifdef BG_TIME_HOST
extern uint32_t bg_time_host_tcnt(void);
extern uint32_t bg_time_host_tcr, bg_time_host_tcor;
#define TCNT0 bg_time_host_tcnt()
#define TCR0 bg_time_host_tcr
#define TCOR0 bg_time_host_tcor
#if KUI_BG_FRAME
extern uint32_t bg_time_host_line(void);
#define SCANLINE_AT_START bg_time_host_line()
#endif
#else
#define TCNT0 (*(volatile const uint32_t *)(uintptr_t)UINT32_C(0xffd8000c))
#define TCR0 (*(volatile const uint16_t *)(uintptr_t)UINT32_C(0xffd80010))
#define TCOR0 (*(volatile const uint32_t *)(uintptr_t)UINT32_C(0xffd80008))
/* SPG_STATUS's scanline (bits 0..9), for the frame row. */
#define SCANLINE_AT_START ((*(volatile const uint32_t *)(uintptr_t)UINT32_C(0xa05f810c)) & 0x3ffu)
#endif

/* Where the timer keeps its words. The run reader has 84 bytes of BSS to
 * spare, so they live in the region's TLB-miss vector, vector400: with the
 * SDK route (KUI_NATIVE_SDK_SCI_ROUTE) the reader never changes VBR, never
 * fills that vector (retail_async.c copies its templates only without the
 * route) and never reads it; nor does the stage. Eight words:
 *   TOKEN       the read pending at the last call's end (0: none; the service
 *               never gives a read token 0)
 *   MARK        TCNT0 at the last call's end
 *   START       TCNT0 at this call's start
 *   SECTORS..   the page's row: sectors the service completed (its own
 *               count, copied at the end), ticks the game waited for reads,
 *               ticks inside GD calls, and TCR0 as read at the end.
 *   SPARE       unused; with KUI_BG_FRAME, the scanline (SPG_STATUS) at
 *               this call's start, for the frame row (bg_bound.c); with
 *               KUI_BG_MAXC, the longest call's ticks (MAXC), shown as the
 *               row's fifth word (docs/background-call-spec.md 5.4). */
#define R kui_retail_async_region
enum { TOKEN, MARK, START, SECTORS, WAIT, CALL, TCR, SPARE, WORDS };
#if !KUI_NATIVE_SDK_SCI_ROUTE
#error "The read timer keeps its words in vector400, which only the SDK route leaves unused"
#endif
_Static_assert(sizeof(R.vector400) == WORDS * sizeof(uint32_t), "the timer's words fill vector400");

#if KUI_BG_DIAG
/* The read-pattern diagnostic (docs/bgdiag-test.md), control only: the
 * control has room, so its words are ordinary BSS. Each read (PIOREAD or
 * DMAREAD) is followed from the start of the call that accepted it:
 *   done      TCNT0 when the service saw its last sector (the wrapper on
 *             kui_retail_gd_progress below), or the end of the call at which
 *             it stopped being pending if that never came (an abort);
 *   BUSY      ticks from the accepting call's start to done: the reader's
 *             time for the read;
 *   LAG       ticks from done to the end of the call at which the game
 *             learns of it;
 *   SEQ       reads that start where the last read ended (lba == the last
 *             read's lba + count), and SEQSECT their sectors;
 *   idle      for a read, the ticks from the last read's done to the start
 *             of the call that accepted it: card time no read was using;
 *   HIDE      for each SEQ read, the lesser of its idle and its BUSY: what a
 *             reader that had read it ahead, straight after the last read,
 *             could have taken off its BUSY;
 *   HIDE16    the same with a 32 KiB buffer: a read of more than 16 sectors
 *             counts that share (16 / count) of it;
 *   IRQ       ticks inside the reader's interrupt, how many, and the
 *             longest one;
 *   NOSTAMP   reads that closed with no done from the progress report, whose
 *             done is then the end of that call (their LAG is 0). */
void kui_bg_time_inner_progress(struct kui_retail_gd *s, uint32_t sectors, uint32_t error);
void kui_retail_gd_progress(struct kui_retail_gd *s, uint32_t sectors, uint32_t error);
uint32_t kui_bg_time_inner_irq(void);
uint32_t kui_bg_time_inner_dispatch(uint32_t event);
uint32_t kui_retail_async_irq(void);
uint32_t kui_retail_sdk_sci_dispatch(uint32_t event);
const uint32_t *kui_bg_diag_rows(void);
enum { READS, SEQ, SEQSECT, MAXSECT, BUSY, LAG, HIDE, HIDE16, IRQT, IRQN, IRQMAX, NOSTAMP, DWORDS };
static struct {
    uint32_t row[DWORDS];
    uint32_t token, done, done_token, start, idle, count, next_lba, last_done;
    bool open, seq, have_last, have_done;
} d;

static void diag_close(uint32_t now) {
    bool stamped = d.done_token == d.token;
    uint32_t done = stamped ? d.done : now;
    if(!stamped) ++d.row[NOSTAMP];
    uint32_t busy = d.start - done;
    d.row[BUSY] += busy;
    d.row[LAG] += done - now;
    if(d.seq) {
        uint32_t hide = d.idle < busy ? d.idle : busy;
        d.row[HIDE] += hide;
        d.row[HIDE16] += d.count > 16u ? hide * 16u / d.count : hide; /* hide < 2^28: 343 s */
    }
    d.last_done = done;
    d.have_done = true;
    d.open = false;
}
/* At a call's end: close the read that is no longer pending, then open the
 * read this call accepted (closed at once if it is already done). */
static void diag_after(uint32_t now, uint32_t start, const struct kui_retail_gd *s) {
    if(d.open && (!s->pending || s->token != d.token)) diag_close(now);
    if(d.open || (s->command != KUI_GD_PIOREAD && s->command != KUI_GD_DMAREAD) || s->token == d.token)
        return;
    d.open = true;
    d.token = s->token;
    d.start = start;
    d.count = s->count;
    d.idle = d.have_done ? d.last_done - start : 0u;
    d.seq = d.have_last && s->lba == d.next_lba;
    d.have_last = true;
    d.next_lba = s->lba + s->count;
    ++d.row[READS];
    if(d.seq) { ++d.row[SEQ]; d.row[SEQSECT] += s->count; }
    if(s->count > d.row[MAXSECT]) d.row[MAXSECT] = s->count;
    if(!s->pending) diag_close(now);
}
void kui_retail_gd_progress(struct kui_retail_gd *s, uint32_t sectors, uint32_t error) {
    uint32_t was = s->pending;
    kui_bg_time_inner_progress(s, sectors, error);
    if(was && !s->pending) { d.done = TCNT0; d.done_token = s->token; }
}
static uint32_t irq_end(uint32_t start, uint32_t result) {
    uint32_t ticks = start - TCNT0;
    d.row[IRQT] += ticks;
    ++d.row[IRQN];
    if(ticks > d.row[IRQMAX]) d.row[IRQMAX] = ticks;
    return result;
}
uint32_t kui_retail_async_irq(void) {
    uint32_t start = TCNT0;
    return irq_end(start, kui_bg_time_inner_irq());
}
uint32_t kui_retail_sdk_sci_dispatch(uint32_t event) {
    uint32_t start = TCNT0;
    return irq_end(start, kui_bg_time_inner_dispatch(event));
}
/* The return page's three rows (retail_resident.c), at the end. */
const uint32_t *kui_bg_diag_rows(void) { return d.row; }
#endif

#if KUI_BG_BOUND
void kui_bg_bound_after(uint32_t now, uint32_t call_start);
uint32_t kui_bg_time_call_start(void);
#endif
#if KUI_BG_INTRO
/* The intro recorder (bg_intro.c), told of each call's end. */
void kui_bg_intro_after(uint32_t now, uint32_t start);
#endif
void kui_retail_async_call(uint32_t function) {
    R.vector400[START] = TCNT0;
#if KUI_BG_FRAME
    /* The frame row (bg_bound.c): the scanline at the call's start, in the
     * spare word. */
    R.vector400[SPARE] = SCANLINE_AT_START;
#endif
    kui_bg_time_inner_call(function);
}
/* The end of a call. If a read was pending at the last call's end, the game
 * has waited for it since then. A read that has ended stops counting here,
 * where the game learns that it ended. */
void kui_retail_async_after(uint32_t function, int32_t result) {
    kui_bg_time_inner_after(function, result);
    uint32_t now = TCNT0, *w = R.vector400;
    const struct kui_retail_gd *s = &R.shared.service;
#if KUI_BG_MAXC
#if KUI_BG_FRAME
#error The frame row keeps the scanline in the spare word
#endif
    uint32_t ticks = w[START] - now;
    w[CALL] += ticks;
    if(ticks > w[SPARE]) w[SPARE] = ticks;
#else
    w[CALL] += w[START] - now;
#endif
    if(w[TOKEN]) w[WAIT] += w[MARK] - now;
    w[TOKEN] = s->pending && (s->command == KUI_GD_PIOREAD || s->command == KUI_GD_DMAREAD) ? s->token : 0u;
    w[MARK] = now;
#if KUI_BG_DIAG
    diag_after(now, w[START], s);
#endif
#if KUI_BG_BOUND
    kui_bg_bound_after(now, w[START]);
#endif
#if KUI_BG_INTRO
    kui_bg_intro_after(now, w[START]);
#endif
}
#if KUI_BG_BOUND
/* The read-boundary timeline (bg_bound.c) follows a read from the start of
 * the call that accepted it. */
uint32_t kui_bg_time_call_start(void) { return R.vector400[START]; }
#endif
#if KUI_BG_FRAME
uint32_t kui_bg_time_call_line(void) { return R.vector400[SPARE]; }
#endif
/* Asked for only by the return page and the stop page, at the end, in place
 * of their last row (retail_resident.c, native_stream_report). */
const uint32_t *kui_bg_time_row(void) {
    uint32_t *w = R.vector400;
    w[SECTORS] = R.shared.service.diag.sectors_read;
    w[TCR] = (int16_t)TCR0;
    return w + SECTORS;
}
