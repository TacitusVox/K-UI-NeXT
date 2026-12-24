/* SPDX-License-Identifier: GPL-3.0-only */
/* A SIZE SKETCH for docs/background-call-spec.md section 4 (the intro
 * recorder). It is not part of any build, has not been run and has no host
 * test: it exists so that the spec's room figures are counted, not guessed.
 * The stand-ins below (struct region, the display functions) only give the
 * compiler the same kind of work as the real ones.
 *
 *   sh4-linux-gnu-gcc -Os -ml -m4-nofpu -ffreestanding -fno-pic -fno-pie \
 *     -fomit-frame-pointer -fno-strict-aliasing -DBINS=75 -c bg_intro_sketch.c
 *
 * One word for each bin of 131,072 TMU0 ticks (167.77 ms), newest BINS bins,
 * most significant byte first:
 *   CC  ticks inside GD calls / 512 (FF: the whole bin)
 *   BB  blocks delivered inside GD calls / 2 (FF: 510 or more)
 *   II  blocks delivered by the reader's interrupt / 2
 *   M   GD calls over 4 ms entered with interrupts open (F: 15 or more)
 *   R   reads accepted (F: 15 or more)
 * and for the session LV: bit n, a call over 4 ms entered at interrupt mask
 * n; bit 16, one entered with SR.BL set. */
#include <stdint.h>
#ifndef BINS
#define BINS 75
#endif
#ifndef LEVELS
#define LEVELS 1
#endif
struct stats { uint32_t irq_blocks, call_blocks, waits, execs, exec_int; };
struct gd { uint32_t pending, command, token; };
struct region { uint32_t vector400[8]; struct stats stats; struct gd service; };
extern struct region R;
extern volatile uint32_t kui_retail_hook_sr;
#define TCNT0 (*(volatile uint32_t *)(uintptr_t)0xffd8000cu)
void retail_display_values(const char *legend, const uint32_t *values, unsigned count);
void retail_display_restore(const void *state);
void retail_display_pause(uint32_t frames);
enum { TOKEN, MARK, START, SECTORS, WAIT, CALL, TCR, SPARE };
enum { BIN_SHIFT = 17, LONG_CALL = 3125 /* 4 ms */ };
/* Little-endian bytes, so that the word prints as CC BB II MR. */
struct bin { uint8_t mr, i, b, cc; };
static struct {
    struct bin ring[BINS];
    uint32_t head[4];           /* AT MARK NOW LV: the page's row */
    uint32_t cc, irq0, call0, token;
    uint16_t bin, b, i;
} I;
static uint8_t top(uint32_t v) { return v > 255u ? 255u : (uint8_t)v; }
/* At the end of every GD call, from the timer's after-wrapper. */
void kui_bg_intro_after(uint32_t now, uint32_t start) {
    uint32_t bin = ~now >> BIN_SHIFT, passed = (bin - I.bin) & 0x7fffu;
    I.bin = (uint16_t)bin;
    if(passed) {
        if(passed > BINS) passed = BINS;
        do {
            if(++I.head[0] >= BINS) I.head[0] = 0;
            *(uint32_t *)&I.ring[I.head[0]] = 0;
        } while(--passed);
        I.cc = 0; I.b = I.i = 0;
    }
    struct bin *e = &I.ring[I.head[0]];
    uint32_t ticks = start - now;
    I.cc += ticks;
    e->cc = top(I.cc >> 9);
    if(ticks > LONG_CALL) {
        uint32_t sr = kui_retail_hook_sr;
#if LEVELS
        I.head[3] |= (sr & 0x10000000u ? 0x10000u : 0u) | 1u << (sr >> 4 & 15u);
#endif
        if(!(sr & 0x100000f0u) && e->mr < 0xf0u) e->mr += 0x10u;
    }
    const struct gd *s = &R.service;
    if(s->pending && (s->command == 16u || s->command == 17u) && s->token != I.token) {
        I.token = s->token;
        if((e->mr & 15u) != 15u) ++e->mr;
    }
    uint32_t irq = R.stats.irq_blocks, call = R.stats.call_blocks;
    I.b += (uint16_t)(call - I.call0); I.i += (uint16_t)(irq - I.irq0);
    I.call0 = call; I.irq0 = irq;
    e->b = top(I.b >> 1); e->i = top(I.i >> 1);
}
/* The return page's row IN AT MARK NOW LV. */
const uint32_t *kui_bg_intro_row(void) {
    I.head[1] = R.vector400[MARK];
    I.head[2] = TCNT0;
    return I.head;
}
/* The ring's page, after the return page's own 15 seconds (this part would
 * live in retail_resident.c, beside the display state). */
void kui_bg_intro_page(const void *display) {
    retail_display_restore(display);
    for(unsigned word = 0; word < BINS; word += 5u)
        retail_display_values("", (const uint32_t *)I.ring + word, 5u);
    retail_display_pause(900u);
}
