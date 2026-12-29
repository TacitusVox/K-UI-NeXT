/* SPDX-License-Identifier: GPL-3.0-only */
/* The boot stage's own code for a memory-fit row
 * (src/loader/native_game_vga_stage.inc, included as it is), run on a made-up
 * program at the real load address: the row is identified on the whole file,
 * then exec_bytes becomes the shorter size K-UI's record names, as
 * native_zero_tail_select() does for a zero or reviewed tail, then the
 * hand-over runs. No game file is needed.
 * With KUI_GAME_MEMORY_FIT_OWN_SIZE=1 every row must be applied for every
 * such size. With 0 the row must be left out for a shorter size: that is
 * what the accepted readers do. tests/test_memory_fit_own_size.py builds and
 * runs both. docs/cdda-sound-memory-games-study.md 8.2,
 * docs/cdda-large-programs-study.md 4 and 6.2. */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include "kui/retail_loader_layout.h"
static uint32_t exec_bytes, boot_crc;
static char shown[64];
static void retail_display_line(const char *s) { snprintf(shown, sizeof shown, "%s", s); }
#include "native_game_vga_stage.inc"

#if !KUI_GAME_MEMORY_FIT
#error "build with KUI_GAME_MEMORY_FIT=1"
#endif

static void put_word(uint8_t *at, uint16_t v) { at[0] = (uint8_t)v; at[1] = (uint8_t)(v >> 8); }

/* The whole program, with every halfword of the row as the row expects it
 * (or, for wrong, its last one not), and nothing else that matters. */
static void fill(uint8_t *x, const struct kui_game_vga_profile *p, bool wrong) {
    for (uint32_t at = 0; at < p->bytes; ++at) x[at] = (uint8_t)(at * 7u + 3u);
    for (size_t k = 0; k < p->count; ++k)
        put_word(x + p->edits[k].offset, (uint16_t)(p->edits[k].expected ^ (wrong && k + 1u == p->count ? 0x0100u : 0u)));
}

/* Applied: the row's halfwords and no other byte. Otherwise: no byte. */
static void check(const uint8_t *x, const struct kui_game_vga_profile *p, bool wrong, bool applied) {
    for (uint32_t at = 0; at < p->bytes; ++at) {
        uint8_t want = (uint8_t)(at * 7u + 3u);
        for (size_t k = 0; k < p->count; ++k) {
            const uint32_t o = p->edits[k].offset;
            if (at != o && at != o + 1u) continue;
            const uint16_t v = applied ? p->edits[k].replacement :
                (uint16_t)(p->edits[k].expected ^ (wrong && k + 1u == p->count ? 0x0100u : 0u));
            want = (uint8_t)(at == o ? v : v >> 8);
        }
        assert(x[at] == want);
    }
}

int main(void) {
    /* Bytes K-UI's record leaves out: none, the direct tail's six
     * (Expendable, Japan), a zero tail's 131,044 (Centipede). */
    static const uint32_t left_out[] = {0u, 6u, 131044u};
    const uintptr_t at = KUI_RETAIL_EXEC_ADDRESS;
    unsigned runs = 0;
    for (size_t i = 0; i < KUI_GAME_MEMORY_FIT_COUNT; ++i) {
        const struct kui_game_vga_profile *p = &kui_game_memory_fit_profiles[i];
        uint8_t *x = mmap((void *)at, p->bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
        assert(x == (uint8_t *)at);
        uint8_t ip[256];
        memset(ip, ' ', sizeof ip);
        ip[0x30 + (p->area == 'J' ? 0 : p->area == 'U' ? 1 : 2)] = (uint8_t)p->area;
        memcpy(ip + 0x40, p->product, strlen(p->product));
        memcpy(ip + 0x4a, p->version, strlen(p->version));
        for (size_t k = 0; k < sizeof left_out / sizeof left_out[0]; ++k) {
            assert(left_out[k] < p->bytes);
            for (unsigned wrong = 0; wrong < 2u; ++wrong) {
                fill(x, p, wrong);
                exec_bytes = p->bytes;
                boot_crc = p->crc;      /* the stage's, of the whole file */
                shown[0] = 0;
                native_memory_fit_identify(ip, x);
                assert(!strncmp(shown, wrong ? "MEMORY FIT: NOT APPLIED - " : "MEMORY FIT: ", wrong ? 26u : 12u));
                assert(wrong || strncmp(shown, "MEMORY FIT: NOT", 15u));
                exec_bytes -= left_out[k];
                kui_native_vga_handoff();
                check(x, p, wrong, !wrong && (KUI_GAME_MEMORY_FIT_OWN_SIZE || !left_out[k]));
                ++runs;
            }
        }
        /* A program that is not the row's stays as it is. */
        fill(x, p, false);
        exec_bytes = p->bytes;
        boot_crc = p->crc ^ 1u;
        native_memory_fit_identify(ip, x);
        kui_native_vga_handoff();
        check(x, p, false, false);
        assert(!munmap(x, p->bytes));
    }
    printf("memory-fit row, own size %d: %u rows, %u hand-overs, %s\n", KUI_GAME_MEMORY_FIT_OWN_SIZE,
        (unsigned)KUI_GAME_MEMORY_FIT_COUNT, runs,
        KUI_GAME_MEMORY_FIT_OWN_SIZE ? "applied at every size" : "applied at the whole size only");
    return 0;
}
