/* SPDX-License-Identifier: GPL-3.0-only */
/* The reader's own low-keep and memory-fit code on the discs' own files:
 * which row each finds, and which halfwords change. rows_real IP.BIN PROGRAM */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/game_low_keep.h"
#include "kui/game_memory_fit.h"
static uint8_t *load(const char *p, uint32_t *n) {
    FILE *f = fopen(p, "rb"); fseek(f, 0, SEEK_END); *n = (uint32_t)ftell(f); rewind(f);
    uint8_t *d = malloc(*n); if (fread(d, 1, *n, f) != *n) exit(2);
    fclose(f); return d;
}
static uint32_t crc32(const uint8_t *p, uint32_t n) {
    uint32_t c = UINT32_MAX;
    while (n--) { c ^= *p++; for (int k = 0; k < 8; ++k) c = c >> 1 ^ (0xedb88320u & (0u - (c & 1u))); }
    return ~c;
}
int main(int argc, char **argv) {
    uint32_t m, n; (void)argc;
    uint8_t *ip = load(argv[1], &m), *d = load(argv[2], &n), *b = malloc(n);
    memcpy(b, d, n);
    const uint32_t crc = crc32(d, n);
    const struct kui_game_vga_profile *l = kui_game_low_keep_candidate(ip, n, crc), *f = kui_game_memory_fit_candidate(ip, n, crc);
    printf("%.10s: low-keep row %s, memory row %s\n", (const char *)ip + 0x40, l ? l->product : "none", f ? f->product : "none");
    if (l) { bool e = kui_game_low_keep_expected(l, d, n); printf("  low-keep: expected %d", e); printf(", applied %d\n", kui_game_low_keep_apply(l, d, n, crc)); }
    if (f) { bool e = kui_game_memory_fit_expected(f, d, n); printf("  memory: expected %d", e); printf(", applied %d\n", kui_game_memory_fit_apply(f, d, n, crc)); }
    for (uint32_t i = 0; i + 1 < n; i += 2) if (memcmp(b + i, d + i, 2)) printf("  8C%06X: %02X%02X -> %02X%02X\n", 0x10000u + i, b[i + 1], b[i], d[i + 1], d[i]);
    b[100] ^= 1; const uint32_t c2 = crc32(b, n);
    printf("  one changed byte elsewhere: %s\n", kui_game_low_keep_candidate(ip, n, c2) || kui_game_memory_fit_candidate(ip, n, c2) ? "a row" : "no row");
    return 0;
}
