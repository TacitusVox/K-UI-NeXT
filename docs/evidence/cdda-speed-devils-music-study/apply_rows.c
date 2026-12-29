/* SPDX-License-Identifier: GPL-3.0-only
 * docs/cdda-speed-devils-music-study.md 7: what the reader's start-up does to one of the owner's programs, with the
 * repository's own tables and routines: its check of how much of the file is the program (a row is applied only if that is
 * the whole file), then the 60 Hz table, then the memory table, each checked against the program as it was read. Built
 * with -DKUI_NATIVE_SPEED_DEVILS_FIT=1 it uses the new rows.
 * usage: apply_rows 1ST_READ.BIN IP.BIN 0|1     1: a television cable on an NTSC console
 * It prints counts and check sums only. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/game_tv60.h"
#include "kui/game_memory_fit.h"
#include "kui/vmu_native_program.h"
static uint32_t crc32(const uint8_t *p, size_t n) {
    uint32_t c = UINT32_MAX;
    while (n--) { c ^= *p++; for (int k = 0; k < 8; ++k) c = (c >> 1) ^ (0xedb88320u & (0u - (c & 1u))); }
    return c ^ UINT32_MAX;
}
int main(int argc, char **argv) {
    if (argc != 4) return 2;
    FILE *f = fopen(argv[1], "rb"), *g = fopen(argv[2], "rb");
    static uint8_t ip[32768], was[16u << 20], now[16u << 20];
    if (!f || !g || fread(ip, 1, sizeof ip, g) < 256) return 2;
    uint32_t n = (uint32_t)fread(was, 1, sizeof was, f), crc = crc32(was, n), changed = 0;
    size_t kept = 0;
    bool whole = kui_vmu_native_program_extent(was, n, 0x8c010000u, &kept) && kept == n;
    memcpy(now, was, n);
    const uint8_t us[5] = {'0', '0', '1', '1', '0'}, eu[5] = {'0', '0', '2', '1', '1'};
    const struct kui_game_vga_profile *tv = kui_game_tv60_candidate(ip, n, crc), *fit = kui_game_memory_fit_candidate(ip, n, crc);
    bool sixty = kui_game_tv60_decide(tv, true, argv[3][0] == '1' ? us : eu) == KUI_GAME_TV60_APPLY && kui_game_tv60_apply(tv, now, n, crc);
    bool room = fit && kui_game_memory_fit_expected(fit, was, n) && kui_game_memory_fit_apply(fit, now, n, crc);
    for (uint32_t i = 0; i + 1 < n; i += 2) changed += was[i] != now[i] || was[i + 1] != now[i + 1];
    printf("  %.10s %.6s, the reader keeps %lu of %lu bytes, %s: 60 Hz row %s, memory row %s, %u halfwords changed, CRC-32 %08X -> %08X\n", (char *)ip + 0x40, (char *)ip + 0x4a,
        (unsigned long)kept, (unsigned long)n,
        argv[3][0] == '1' ? "NTSC console, television cable" : "PAL console", sixty ? "used" : tv ? "not used" : "none", room ? "used" : "NOT USED", changed, crc, crc32(now, n));
    return room && whole ? 0 : 1;
}
