/* SPDX-License-Identifier: GPL-3.0-only */
/* Check 8 (docs/cdda-nine-mb-programs-study.md 7.4): no halfword of a memory-fit row lies in a VGA patch of the same
 * program (its halfword edits, its spans, or the bytes a span copies), for every row of the reader's table with reader M's switches.
 * usage: cc -DKUI_NATIVE_SG2=1 -DKUI_NATIVE_PLASMA_E=1 -Iinclude vga_overlap.c && ./a.out */
#include "kui/game_vga.h"
#include "kui/game_memory_fit.h"
#include <stdio.h>
#include <string.h>
static unsigned meets(uint32_t half, uint32_t at, uint32_t n) { return half + 2u > at && half < at + n; }
int main(void) {
    unsigned bad = 0;
    for(size_t i = 0; i < KUI_GAME_MEMORY_FIT_COUNT; i++) {
        const struct kui_game_vga_profile *f = &kui_game_memory_fit_profiles[i];
        unsigned met = 0, bytes = 0, clash = 0;
        for(size_t j = 0; j < sizeof(kui_game_vga_profiles) / sizeof(kui_game_vga_profiles[0]); j++) {
            const struct kui_game_vga_profile *v = &kui_game_vga_profiles[j];
            if(v->bytes != f->bytes || strcmp(v->product, f->product) || strcmp(v->version, f->version))continue;
            met++;
            for(size_t b = 0; b < v->count; b++) {
                bytes += 2u;
                for(size_t a = 0; a < f->count; a++)clash += meets(f->edits[a].offset, v->edits[b].offset, 2u);
            }
            for(size_t b = 0; b < v->span_count; b++) {
                bytes += v->spans[b].length;
                for(size_t a = 0; a < f->count; a++)
                    clash += meets(f->edits[a].offset, v->spans[b].offset, v->spans[b].length) ||
                        (!v->spans[b].replacement && meets(f->edits[a].offset, v->spans[b].source_offset, v->spans[b].length));
            }
        }
        printf("%s %s: %u VGA profile, %u bytes; %u of the row's %u halfwords among them\n", f->product, f->version, met, bytes,
            clash, (unsigned)f->count);
        bad += clash;
    }
    puts(bad ? "FAIL" : "no clash"); return bad != 0;
}
