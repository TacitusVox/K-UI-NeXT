/* SPDX-License-Identifier: GPL-3.0-only */
/* The reader's own memory-fit code on the disc's own files: which row the IP
 * and the program find, and which bytes it changes. fit_real IP.BIN SDO.BIN */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
    const struct kui_game_vga_profile *p = kui_game_memory_fit_candidate(ip, n, crc);
    printf("row: %s\n", p ? p->product : "none");
    if (!p) return 1;
    printf("expected bytes there: %d\n", kui_game_memory_fit_expected(p, d, n));
    printf("applied: %d\n", kui_game_memory_fit_apply(p, d, n, crc));
    for (uint32_t i = 0; i < n; ++i) if (d[i] != b[i]) printf("  8C%06X: %02X -> %02X\n", 0x10000u + i, b[i], d[i]);
    printf("block size now %u\n", d[0x53ee0] | d[0x53ee1] << 8 | (uint32_t)d[0x53ee2] << 16 | (uint32_t)d[0x53ee3] << 24);
    b[100] ^= 1; printf("one changed byte elsewhere: %s\n", kui_game_memory_fit_candidate(ip, n, crc32(b, n)) ? "a row" : "no row");
    return 0;
}
