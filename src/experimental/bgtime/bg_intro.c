/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI intro recorder by Michael Goers: a measuring module for the read
 * timer's control and the wide tail build (docs/background-call-spec.md 4,
 * 22 December 2026). Test only: linked only by
 * Makefile.native-standalone-bgintro-test.
 *
 * It answers, bin by bin over the last 10 to 12.6 seconds before the return,
 * how much of the game's time went inside GD calls and who brought the
 * blocks. It reads the game's TMU0 counter (the timer's own clock) and the
 * scheduler's own block counts, and changes nothing the reader does.
 *
 * Time is cut into bins of 131,072 TMU0 ticks (167.77 ms, ten frames): the
 * bin number is the inverted count shifted right by 17. A ring of
 * KUI_BG_INTRO_BINS words holds the newest bins. At the end of every GD call
 * (bg_time.c's after-wrapper) the ring steps on once for every bin that has
 * passed, clearing each word it steps to, and the call is added, whole, to
 * the bin it ends in. One word a bin, most significant byte first:
 *   CC  ticks inside GD calls / 512 (FF: the whole bin)
 *   BB  blocks delivered inside GD calls / 2 (the wire brings F1 a bin)
 *   II  blocks delivered by the reader's interrupt / 2, counted at the next
 *       call's end
 *   M   (high digit) calls longer than 4 ms entered with interrupts open
 *       (the caller's SR & 0x100000f0 is 0); F: 15 or more
 *   R   (low digit) reads accepted (a PIOREAD or DMAREAD pending at a call's
 *       end with a new token); F: 15 or more
 * Every field stops at its full value. For the session, LV: bit n set when a
 * call longer than 4 ms was entered at interrupt mask n, bit 16 when one was
 * entered with SR.BL set.
 *
 * The page row IN AT MARK NOW LV: the ring position of the newest bin, TMU0
 * at the last call's end (the timer's MARK), TMU0 as the row is drawn, LV.
 * The second page is the ring, five words a line from word 0. */
#include <stdint.h>
#include <stdbool.h>
#include "kui/gd_service.h"
#include "retail_async.h"

#ifndef KUI_BG_INTRO_BINS
#error KUI_BG_INTRO_BINS (the ring length) comes from Makefile.native-standalone-bgintro-test
#endif
#if KUI_BG_INTRO_BINS % 5 || KUI_BG_INTRO_BINS < 5 || KUI_BG_INTRO_BINS > 75
#error The ring is whole lines of five words, at most one page of fifteen
#endif
#ifndef KUI_BG_INTRO_LEVELS
#define KUI_BG_INTRO_LEVELS 1
#endif

#ifdef BG_TIME_HOST
extern uint32_t bg_time_host_tcnt(void);
#define TCNT0 bg_time_host_tcnt()
#else
#define TCNT0 (*(volatile const uint32_t *)(uintptr_t)UINT32_C(0xffd8000c))
#endif
#define R kui_retail_async_region
extern volatile uint32_t kui_retail_hook_sr;

void kui_bg_intro_after(uint32_t now, uint32_t start);
const uint32_t *kui_bg_intro_row(void);
const uint32_t *kui_bg_intro_ring(void);

/* bg_time.c's words in vector400: MARK is TMU0 at the last call's end. */
enum { BG_TIME_MARK = 1 };
enum { BIN_SHIFT = 17, BIN_MASK = 0x7fffu, LONG_CALL = 3125u /* 4 ms */ };
/* Little-endian bytes, so that the word prints as CC BB II MR. */
struct bin { uint8_t mr, i, b, cc; };
static struct {
    struct bin ring[KUI_BG_INTRO_BINS];
    uint32_t head[4];           /* AT MARK NOW LV: the page's row */
    uint32_t cc, irq0, call0, token;
    uint16_t bin, b, i;
} bg_intro;
#define I bg_intro

static uint8_t top(uint32_t v) { return v > 255u ? 255u : (uint8_t)v; }
/* At the end of every GD call, from the timer's after-wrapper. */
void kui_bg_intro_after(uint32_t now, uint32_t start) {
    uint32_t bin = ~now >> BIN_SHIFT, passed = (bin - I.bin) & BIN_MASK;
    I.bin = (uint16_t)bin;
    if(passed) {
        if(passed > KUI_BG_INTRO_BINS) passed = KUI_BG_INTRO_BINS;
        do {
            if(++I.head[0] >= KUI_BG_INTRO_BINS) I.head[0] = 0;
            I.ring[I.head[0]] = (struct bin){0, 0, 0, 0};
        } while(--passed);
        I.cc = 0; I.b = I.i = 0;
    }
    struct bin *e = &I.ring[I.head[0]];
    uint32_t ticks = start - now;
    I.cc += ticks;
    e->cc = top(I.cc >> 9);
    if(ticks > LONG_CALL) {
        uint32_t sr = kui_retail_hook_sr;
#if KUI_BG_INTRO_LEVELS
        I.head[3] |= (sr & UINT32_C(0x10000000) ? UINT32_C(0x10000) : 0u) | UINT32_C(1) << (sr >> 4 & 15u);
#endif
        if(!(sr & UINT32_C(0x100000f0)) && e->mr < 0xf0u) e->mr += 0x10u;
    }
    const struct kui_retail_gd *s = &R.shared.service;
    if(s->pending && (s->command == KUI_GD_PIOREAD || s->command == KUI_GD_DMAREAD) && s->token != I.token) {
        I.token = s->token;
        if((e->mr & 15u) != 15u) ++e->mr;
    }
    uint32_t irq = R.engine.stats.irq_blocks, call = R.engine.stats.call_blocks;
    I.b += (uint16_t)(call - I.call0); I.i += (uint16_t)(irq - I.irq0);
    I.call0 = call; I.irq0 = irq;
    e->b = top(I.b >> 1u); e->i = top(I.i >> 1u);
}
/* The return page's row IN AT MARK NOW LV, at the end. */
const uint32_t *kui_bg_intro_row(void) {
    I.head[1] = R.vector400[BG_TIME_MARK];
    I.head[2] = TCNT0;
    return I.head;
}
/* The ring, word 0 first, for the second page. */
const uint32_t *kui_bg_intro_ring(void) { return (const uint32_t *)(const void *)I.ring; }
