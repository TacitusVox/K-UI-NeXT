/* SPDX-License-Identifier: GPL-3.0-only */
/* The four discs' rows through the reader's own header, on the owner's programs read in place: each program finds its own
 * row and no other, the row's expected halfwords are there, a wrong CRC or one changed halfword refuses it, and after it
 * the pool starts above the program. Prints addresses and halfwords' places, no program bytes.
 * Build in a tree with trial.patch: cc -DKUI_NATIVE_SG2=1 -DKUI_NATIVE_PLASMA_E=1 -I include fit_rows.c -lz
 * usage: fit_rows [1ST_READ.BIN IP.BIN]... */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include "kui/game_memory_fit.h"
static uint8_t *load(const char *p, size_t *n) {
    FILE *f = fopen(p, "rb"); assert(f); fseek(f, 0, SEEK_END); *n = (size_t)ftell(f); rewind(f);
    uint8_t *b = malloc(*n); assert(b && fread(b, 1, *n, f) == *n); fclose(f); return b;
}
static uint32_t word(const uint8_t *b, uint32_t at) {
    at -= 0x8c010000u; return b[at] | (uint32_t)b[at + 1] << 8 | (uint32_t)b[at + 2] << 16 | (uint32_t)b[at + 3] << 24;
}
int main(int c, char **v) {
    const int games = (c - 1) / 2; assert(c > 2 && c % 2);
    uint8_t *b[8], *ip[8]; size_t n[8], m; uint32_t crc[8];
    const struct kui_game_vga_profile *row[8];
    for (int i = 0; i < games; ++i) {
        b[i] = load(v[1 + 2 * i], &n[i]); ip[i] = load(v[2 + 2 * i], &m); crc[i] = (uint32_t)crc32(0, b[i], (uInt)n[i]);
        row[i] = kui_game_memory_fit_candidate(ip[i], (uint32_t)n[i], crc[i]);
        assert(row[i] && row[i]->count == 6);
        assert(!kui_game_memory_fit_candidate(ip[i], (uint32_t)n[i], crc[i] ^ 1u));
        for (int k = 0; k < i; ++k) assert(row[k] != row[i]);
    }
    printf("%u rows in the table with these switches\n", (unsigned)KUI_GAME_MEMORY_FIT_COUNT);
    for (int i = 0; i < games; ++i) {
        unsigned own = 0, taken = 0;
        for (size_t r = 0; r < KUI_GAME_MEMORY_FIT_COUNT; ++r) {
            const struct kui_game_vga_profile *p = &kui_game_memory_fit_profiles[r];
            const bool fits = p->bytes == n[i] && p->crc == crc[i] && kui_game_memory_fit_expected(p, b[i], (uint32_t)n[i]);
            taken += fits; own += fits && p == row[i];
        }
        assert(own == 1 && taken == 1);
        const uint32_t literal = 0x8c010000u + row[i]->edits[4].offset, before = word(b[i], word(b[i], literal));
        uint8_t *old = malloc(n[i]); memcpy(old, b[i], n[i]);
        b[i][row[i]->edits[2].offset] ^= 1u; assert(!kui_game_memory_fit_expected(row[i], b[i], (uint32_t)n[i]));
        b[i][row[i]->edits[2].offset] ^= 1u; assert(kui_game_memory_fit_apply(row[i], b[i], (uint32_t)n[i], crc[i]));
        unsigned changed = 0;
        for (size_t at = 0; at < n[i]; at += 2) changed += b[i][at] != old[at] || (at + 1 < n[i] && b[i][at + 1] != old[at + 1]);
        assert(changed == 6);
        const uint32_t end = word(b[i], word(b[i], literal)), pool = (end & ~31u) + 32u, top = 0x8c010000u + (uint32_t)n[i];
        assert(pool > top - 32u && pool >= top && pool - top < 32u);
        printf("%.10s %s: row found, 6 halfwords changed; end word %08X at %08X (was %08X at %08X); pool from %08X, "
               "%u bytes above the program's end %08X\n", row[i]->product, row[i]->version, (unsigned)end,
               (unsigned)word(b[i], literal), (unsigned)before, (unsigned)word(old, literal), (unsigned)pool,
               (unsigned)(pool - top), (unsigned)top);
        free(old);
    }
    puts("each row takes its own program and no other: ok");
    return 0;
}
