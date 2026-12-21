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
 * renames five public functions in the objects of retail_async.c and sci3.c,
 * so that the functions below sit in front of them:
 *   kui_retail_async_call        a GD call's start;
 *   kui_retail_async_after       its end;
 *   kui_retail_async_irq         the reader's interrupt, by its own vector;
 *   kui_retail_sdk_sci_dispatch  the same, by the game's SDK route;
 *   kui_sci_stream_stats         prints the timer's rows on the return page.
 * Inside retail_async.c the SDK route calls the renamed interrupt, so one
 * interrupt is timed once. With the renames gone the reader is the same
 * reader again.
 *
 * The clock. TMU0 as the game's SDK runs it: counting down from 0xffffffff
 * at Pck/64, 781,250 ticks a second, 1.28 us a tick (include/kui/
 * toy_pilot_clock.h). TCR0 and TCOR0 are shown as read at the end, so the
 * page itself says whether that held. A difference is taken modulo 2^32.
 *
 * What is timed. A GD call from the reader's start of it to its end, and an
 * interrupt from its entry to its return: the processor time the reader takes
 * from the game. A read (PIOREAD or DMAREAD) from the start of the call that
 * accepted it to the end of the call or interrupt after which it is no
 * longer pending: the time the game waits for that read. Its bytes are the
 * bytes the read had completed then. GD calls and the interrupt run with
 * interrupts masked and never nest, so one start time each is enough. */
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
#else
#define TCNT0 (*(volatile const uint32_t *)(uintptr_t)UINT32_C(0xffd8000c))
#define TCR0 (*(volatile const uint16_t *)(uintptr_t)UINT32_C(0xffd80010))
#define TCOR0 (*(volatile const uint32_t *)(uintptr_t)UINT32_C(0xffd80008))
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
 *   SPARE       unused. */
#define R kui_retail_async_region
enum { TOKEN, MARK, START, SECTORS, WAIT, CALL, TCR, SPARE, WORDS };
#if !KUI_NATIVE_SDK_SCI_ROUTE
#error "The read timer keeps its words in vector400, which only the SDK route leaves unused"
#endif
_Static_assert(sizeof(R.vector400) == WORDS * sizeof(uint32_t), "the timer's words fill vector400");

void kui_retail_async_call(uint32_t function) {
    R.vector400[START] = TCNT0;
    kui_bg_time_inner_call(function);
}
/* The end of a call. If a read was pending at the last call's end, the game
 * has waited for it since then. A read that has ended stops counting here,
 * where the game learns that it ended. */
void kui_retail_async_after(uint32_t function, int32_t result) {
    kui_bg_time_inner_after(function, result);
    uint32_t now = TCNT0, *w = R.vector400;
    const struct kui_retail_gd *s = &R.shared.service;
    w[CALL] += w[START] - now;
    if(w[TOKEN]) w[WAIT] += w[MARK] - now;
    w[TOKEN] = s->pending && (s->command == KUI_GD_PIOREAD || s->command == KUI_GD_DMAREAD) ? s->token : 0u;
    w[MARK] = now;
}
/* Asked for only by the return page and the stop page, at the end, in place
 * of their last row (retail_resident.c, native_stream_report). */
const uint32_t *kui_bg_time_row(void) {
    uint32_t *w = R.vector400;
    w[SECTORS] = R.shared.service.diag.sectors_read;
    w[TCR] = (int16_t)TCR0;
    return w + SECTORS;
}
