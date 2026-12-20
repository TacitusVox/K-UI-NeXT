/* SPDX-License-Identifier: GPL-3.0-only */
/* What the Standard reader's own pacing (src/core/retail_pace.c, unchanged)
 * grants for a given measured cost per sector. A host run of that file, not
 * a console result.
 *   cc -std=c11 -Iinclude docs/evidence/sci4-spec/pace.c src/core/retail_pace.c -o pace && ./pace */
#include "kui/retail_pace.h"
#include <stdio.h>

static uint32_t budget(uint32_t per16, uint32_t still, uint32_t line) {
    struct kui_retail_pace p = {0};
    p.period = 525; p.vbi = 260; p.line = line; p.per = per16; p.still = still;
    return kui_retail_pace_budget(&p, 2, 8); /* KUI_RETAIL_GD_STEP_SECTORS, KUI_RETAIL_GD_STEP_MAX */
}
int main(void) {
    /* A tick is one scanline: 1/(59.94 * 525) s = 31.78 microseconds. */
    const double tick = 1e6 / (59.94 * 525.0);
    printf("period 525, vblank-in 260; one tick = %.2f us; COST16 = ticks per sector * 16\n\n", tick);
    printf("moving screen (fewer than 12 unchanged frames): sectors granted per step\n");
    uint32_t last = 0;
    for(uint32_t per = 1500; per >= 600; --per) {
        uint32_t n = budget(per, 0, 0);
        if(n != last) printf("  COST16 <= %4u (%.3f ms per sector): %u sectors\n", per, per / 16.0 * tick / 1000.0, n);
        last = n;
    }
    printf("\nstill screen (12 or more unchanged frames): sectors granted, by where in the frame the step starts\n");
    printf("  %-28s", "COST16 (ms per sector)");
    static const uint32_t lines[] = {261, 400, 524, 100, 200, 259};
    for(unsigned i = 0; i < 6; ++i) printf(" line %3u", lines[i]);
    printf("   an 8-sector step lasts\n");
    static const uint32_t pers[] = {1104, 1048, 1000, 971, 940, 900, 860};
    for(unsigned j = 0; j < 7; ++j) {
        printf("  %4u (%.3f)%15s", pers[j], pers[j] / 16.0 * tick / 1000.0, "");
        for(unsigned i = 0; i < 6; ++i) printf(" %8u", budget(pers[j], 12, lines[i]));
        printf("   %.0f ticks = %.2f ms (a frame is 525 ticks = %.2f ms)\n", pers[j] / 2.0, pers[j] / 2.0 * tick / 1000.0,
            525 * tick / 1000.0);
    }
    return 0;
}
