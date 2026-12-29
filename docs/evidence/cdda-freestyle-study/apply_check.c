/* SPDX-License-Identifier: GPL-3.0-only */
/* The proposed second edit, run through K-UI's own low-keep code (include/kui/game_low_keep.h) on the
 * owner's program, read in place. Prints addresses, counts and check sums only.
 * build: cc -std=c11 -O1 -I TREE/include apply_check.c -o apply_check
 * run:   ./apply_check DIR_OF_THE_DISC [EDITED_COPY]   (the copy is for the model; never keep it) */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/game_low_keep.h"

static uint32_t crc32_of(const uint8_t *p, size_t n) {
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; ++i) { c ^= p[i]; for (int k = 0; k < 8; ++k) c = c >> 1 ^ (c & 1 ? 0xEDB88320u : 0); }
    return ~c;
}
static uint8_t *slurp(const char *dir, const char *name, size_t *n) {
    char path[1024]; snprintf(path, sizeof path, "%s/%s", dir, name);
    FILE *f = fopen(path, "rb"); if (!f) { perror(path); exit(2); }
    fseek(f, 0, SEEK_END); *n = (size_t)ftell(f); rewind(f);
    uint8_t *b = malloc(*n + 16); if (fread(b, 1, *n, f) != *n) exit(2);
    fclose(f); return b;
}
static const struct kui_game_vga_edit proposed[] = {
    {0x09476c, 0x410b, 0x0009}, /* 8C0A476C: the clear at start (accepted list, 9 December) */
    {0x09a350, 0x0194, 0x0009}, /* 8C0AA350: the byte written at every V-blank (new) */
};
static unsigned changed(const uint8_t *a, const uint8_t *b, size_t n) {
    unsigned c = 0; for (size_t i = 0; i < n; ++i) c += a[i] != b[i]; return c;
}
int main(int argc, char **argv) {
    if (argc < 2) return 2;
    size_t n, ip_n; uint8_t *boot = slurp(argv[1], "1ST_READ.BIN", &n), *ip = slurp(argv[1], "IP.BIN", &ip_n);
    const uint32_t crc = crc32_of(boot, n);
    printf("program %zu bytes, CRC-32 %08X\n", n, crc);
    const struct kui_game_vga_profile *now = kui_game_low_keep_candidate(ip, (uint32_t)n, crc);
    assert(now && now->count == 1 && kui_game_low_keep_expected(now, boot, (uint32_t)n));
    printf("today's list: matched, %zu edit\n", now->count);
    struct kui_game_vga_profile p = *now; p.edits = proposed; p.count = 2;
    assert(kui_game_low_keep_expected(&p, boot, (uint32_t)n));
    uint8_t *a = malloc(n), *b = malloc(n); memcpy(a, boot, n); memcpy(b, boot, n);
    assert(kui_game_low_keep_apply(now, a, (uint32_t)n, crc) && kui_game_low_keep_apply(&p, b, (uint32_t)n, crc));
    printf("today's edit: %u bytes changed, CRC-32 %08X\n", changed(boot, a, n), crc32_of(a, n));
    printf("both edits:   %u bytes changed, CRC-32 %08X\n", changed(boot, b, n), crc32_of(b, n));
    /* a wrong halfword anywhere: nothing is written */
    uint8_t *c = malloc(n); memcpy(c, boot, n); c[proposed[1].offset] ^= 1; memcpy(a, c, n);
    assert(!kui_game_low_keep_apply(&p, c, (uint32_t)n, crc) && !memcmp(a, c, n));
    assert(!kui_game_low_keep_apply(&p, c, (uint32_t)n, crc ^ 1u) && !memcmp(a, c, n));
    printf("one wrong halfword, or another program's check sum: nothing written\n");
    if (argc > 2) { FILE *f = fopen(argv[2], "wb"); assert(f && fwrite(b, 1, n, f) == n); fclose(f); }
    return 0;
}
