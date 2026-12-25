/* SPDX-License-Identifier: GPL-3.0-only */
/* docs/cdda-speed-devils-5b-spec.md, check 1. Synthetic cases always run.
 * With arguments (for each row of the table below, in its order, the disc's
 * program and its IP.BIN; the owner's files, never committed) it also runs
 * the original-backed cases.
 * tests/test_game_memory_fit.py builds it with one macro for each option it
 * is given. The table holds the rows of all of them, as the catalog does. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/game_memory_fit.h"
#include "kui/hash.h"

/* The spec's tables, written out independently of the catalog. */
struct spec_edit { uint32_t offset; uint16_t expected, replacement; };
/* A 32-bit word of the program before and after the row. */
struct spec_literal { uint32_t at, before, after; };
struct spec_entry {
    const char *product, *version; char area; uint32_t bytes, crc; const char *sha;
    const struct spec_edit *edits; size_t count;
    const struct spec_literal *literals; size_t literal_count;
    /* Design M and Stunt GP: the word that takes the pool's new end word. */
    uint32_t pad;
};
#define EDITS(...) .edits = (const struct spec_edit[]){__VA_ARGS__}, \
    .count = sizeof((const struct spec_edit[]){__VA_ARGS__}) / sizeof(struct spec_edit)
#define LITERALS(...) .literals = (const struct spec_literal[]){__VA_ARGS__}, \
    .literal_count = sizeof((const struct spec_literal[]){__VA_ARGS__}) / sizeof(struct spec_literal)

/* One block per option: the row's identity, the whole file's SHA-256, its
 * halfwords, and the 32-bit words they change (none, if the halfwords are
 * code). A new disc needs this block and nothing else here. The order here
 * need not be the catalog's: rows are found by their identity. The lines that
 * only name an option keep a place for work under way, so that branches merge
 * without a conflict: put your block directly under its name. An option that
 * changes Speed Devils' rows wraps these three in #if and #else. */
static const struct spec_entry spec[] = {
    /* --speed-devils */
#if defined(KUI_NATIVE_SPEED_DEVILS_FIT) && KUI_NATIVE_SPEED_DEVILS_FIT
    /* docs/cdda-speed-devils-music-study.md 7.2: the race block and the
     * fixed places of the race recorder and the ghost; then block 0, the
     * picture block's place in both loaders and the menus' page block. */
    {"T17702N   ", "V1.004", 'U', 3564486u, 0x5cc79176u,
        "622b44d86fec45d0855f427e4de68337d0f986997c466f5d997acaa7822371bd",
        EDITS({0x00E19E, 0x0090, 0x008B}, {0x050FEE, 0x4C0B, 0xD0A8}, {0x05117E, 0x4C0B, 0xD044},
              {0x051290, 0x0009, 0x0000}, {0x051292, 0x0009, 0x8C27}, {0x053800, 0x4C0B, 0xD02E},
              {0x0538BC, 0x0009, 0x0000}, {0x0538BE, 0x0009, 0x8C29}, {0x00E19A, 0x0006, 0x0008},
              {0x0057E8, 0xE4FA, 0x0000}, {0x0057EA, 0x8C01, 0x8CFE}, {0x00575C, 0x430B, 0x6033},
              {0x0057C4, 0x430B, 0x0009}, {0x005B40, 0x420B, 0x0009}, {0x005C38, 0xE4FA, 0x0000},
              {0x005C3A, 0x8C01, 0x8CFE}, {0x005BD0, 0x430B, 0x6033}, {0x005EB0, 0x430B, 0x0009},
              {0x0A4300, 0x8D80, 0xA000}, {0x0A4302, 0x005B, 0x0058}),
        LITERALS({0x00E19C, 0x00900000u, 0x008b0000u}, {0x051290, 0x00090009u, 0x8c270000u},
                 {0x0538BC, 0x00090009u, 0x8c290000u}, {0x00E198, 0x00066800u, 0x00086800u},
                 {0x0057E8, 0x8c01e4fau, 0x8cfe0000u}, {0x005C38, 0x8c01e4fau, 0x8cfe0000u},
                 {0x0A4300, 0x005b8d80u, 0x0058a000u})},
    {"T17702D 50", "V1.004", 'E', 3565030u, 0x18eb83dau,
        "4604500e26b36421eb152d0cabd6415a761c4c7a99f9b695de32db75c63cbe3a",
        EDITS({0x00E33E, 0x0090, 0x008B}, {0x05114E, 0x4C0B, 0xD0A8}, {0x0512DE, 0x4C0B, 0xD044},
              {0x0513F0, 0x0009, 0x0000}, {0x0513F2, 0x0009, 0x8C27}, {0x053960, 0x4C0B, 0xD02E},
              {0x053A1C, 0x0009, 0x0000}, {0x053A1E, 0x0009, 0x8C29}, {0x00E33A, 0x0006, 0x0008},
              {0x0057E8, 0xE69A, 0x0000}, {0x0057EA, 0x8C01, 0x8CFE}, {0x00575C, 0x430B, 0x6033},
              {0x0057C4, 0x430B, 0x0009}, {0x005B40, 0x420B, 0x0009}, {0x005C38, 0xE69A, 0x0000},
              {0x005C3A, 0x8C01, 0x8CFE}, {0x005BD0, 0x430B, 0x6033}, {0x005EB0, 0x430B, 0x0009},
              {0x0A6260, 0x8D80, 0xA000}, {0x0A6262, 0x005B, 0x0058}),
        LITERALS({0x00E33C, 0x00900000u, 0x008b0000u}, {0x0513F0, 0x00090009u, 0x8c270000u},
                 {0x053A1C, 0x00090009u, 0x8c290000u}, {0x00E338, 0x00066800u, 0x00086800u},
                 {0x0057E8, 0x8c01e69au, 0x8cfe0000u}, {0x005C38, 0x8c01e69au, 0x8cfe0000u},
                 {0x0A6260, 0x005b8d80u, 0x0058a000u})},
    {"T17702M   ", "V1.005", 'J', 3564678u, 0x6d8d7037u,
        "ddd8015f89b68d2008353aadcfaec2691be85c61fa7cd67959f94969d1f2aaf7",
        EDITS({0x00E17E, 0x0090, 0x008B}, {0x05098E, 0x4C0B, 0xD0A8}, {0x050B1E, 0x4C0B, 0xD044},
              {0x050C30, 0x0009, 0x0000}, {0x050C32, 0x0009, 0x8C27}, {0x0531A0, 0x4C0B, 0xD02E},
              {0x05325C, 0x0009, 0x0000}, {0x05325E, 0x0009, 0x8C29}, {0x00E17A, 0x0006, 0x0008},
              {0x0057E8, 0xE4DA, 0x0000}, {0x0057EA, 0x8C01, 0x8CFE}, {0x00575C, 0x430B, 0x6033},
              {0x0057C4, 0x430B, 0x0009}, {0x005B40, 0x420B, 0x0009}, {0x005C38, 0xE4DA, 0x0000},
              {0x005C3A, 0x8C01, 0x8CFE}, {0x005BD0, 0x430B, 0x6033}, {0x005EB0, 0x430B, 0x0009},
              {0x0A4220, 0x8D80, 0xA000}, {0x0A4222, 0x005B, 0x0058}),
        LITERALS({0x00E17C, 0x00900000u, 0x008b0000u}, {0x050C30, 0x00090009u, 0x8c270000u},
                 {0x05325C, 0x00090009u, 0x8c290000u}, {0x00E178, 0x00066800u, 0x00086800u},
                 {0x0057E8, 0x8c01e4dau, 0x8cfe0000u}, {0x005C38, 0x8c01e4dau, 0x8cfe0000u},
                 {0x0A4220, 0x005b8d80u, 0x0058a000u})},
#else
    /* docs/cdda-speed-devils-5b-spec.md: the two size words side by side. */
    {"T17702N   ", "V1.004", 'U', 3564486u, 0x5cc79176u,
        "622b44d86fec45d0855f427e4de68337d0f986997c466f5d997acaa7822371bd",
        EDITS({0x00E198, 0x6800, 0x6000}, {0x00E19E, 0x0090, 0x008C}),
        LITERALS({0x00E198, 0x00066800u, 0x00066000u}, {0x00E19C, 0x00900000u, 0x008c0000u})},
    {"T17702D 50", "V1.004", 'E', 3565030u, 0x18eb83dau,
        "4604500e26b36421eb152d0cabd6415a761c4c7a99f9b695de32db75c63cbe3a",
        EDITS({0x00E33E, 0x0090, 0x008C}),
        LITERALS({0x00E338, 0x00066800u, 0x00066800u}, {0x00E33C, 0x00900000u, 0x008c0000u})},
    {"T17702M   ", "V1.005", 'J', 3564678u, 0x6d8d7037u,
        "ddd8015f89b68d2008353aadcfaec2691be85c61fa7cd67959f94969d1f2aaf7",
        EDITS({0x00E178, 0x6800, 0x6000}, {0x00E17E, 0x0090, 0x008C}),
        LITERALS({0x00E178, 0x00066800u, 0x00066000u}, {0x00E17C, 0x00900000u, 0x008c0000u})},
#endif
    /* --sg2 */
#if defined(KUI_NATIVE_SG2) && KUI_NATIVE_SG2
    /* docs/cdda-sg2-plasma-study.md 6.1: the translucent list's size; the new
     * end word over two padding halfwords; the start-up's literal, which
     * named crt0's end word, names the new word (load 8C010000). */
    {"6107181   ", "V1.000", 'J', 9513816u, 0x780dcabau,
        "21d80772199f159d2ffe5d7589091fb91ead3cd5b392e6b47dad1e088c18bb5f",
        EDITS({0x7F68DC, 0x7000, 0x5000}, {0x7F68DE, 0x0017, 0x0016}, {0x852DAC, 0x0900, 0x2B40},
              {0x852DAE, 0x0900, 0x8C92}, {0x852DCC, 0x0594, 0x2DAC}, {0x852DCE, 0x8C0A, 0x8C86}),
        LITERALS({0x7F68DC, 0x00177000u, 0x00165000u}, {0x852DAC, 0x09000900u, 0x8c922b40u},
                 {0x852DCC, 0x8c0a0594u, 0x8c862dacu}), .pad = 0x852DAC},
    {"T1204M    ", "V1.002", 'J', 9514072u, 0x3235bbf6u,
        "7b33bdd5a66a919d8b92594dca8a28a3d5b5c48484342c587c0d4d5a634d6037",
        EDITS({0x7F68DC, 0x7000, 0x5000}, {0x7F68DE, 0x0017, 0x0016}, {0x852D8C, 0x0900, 0x2C40},
              {0x852D8E, 0x0900, 0x8C92}, {0x852DAC, 0x05D4, 0x2D8C}, {0x852DAE, 0x8C0A, 0x8C86}),
        LITERALS({0x7F68DC, 0x00177000u, 0x00165000u}, {0x852D8C, 0x09000900u, 0x8c922c40u},
                 {0x852DAC, 0x8c0a05d4u, 0x8c862d8cu}), .pad = 0x852D8C},
    {"T1207N    ", "V1.001", 'U', 9514104u, 0x0b9bd71cu,
        "925624720fa1825f9b107cbe860e168ae391f78046df8c3516a1e4a9dc9d493d",
        EDITS({0x7F68BC, 0x7000, 0x5000}, {0x7F68BE, 0x0017, 0x0016}, {0x852D6C, 0x0900, 0x2C60},
              {0x852D6E, 0x0900, 0x8C92}, {0x852D8C, 0x06B4, 0x2D6C}, {0x852D8E, 0x8C0A, 0x8C86}),
        LITERALS({0x7F68BC, 0x00177000u, 0x00165000u}, {0x852D6C, 0x09000900u, 0x8c922c60u},
                 {0x852D8C, 0x8c0a06b4u, 0x8c862d6cu}), .pad = 0x852D6C},
#endif
    /* --viva */
#if defined(KUI_NATIVE_VIVA_STACK) && KUI_NATIVE_VIVA_STACK
    /* docs/cdda-viva-stack-spec.md 2: the pool's RAM end. */
    {"T-45003D50", "V1.002", 'E', 1581356u, 0x148a42b9u,
        "de2e2d76fb01b50df1b82b51576fcbad88b3266448a4801133317b54178b884c",
        EDITS({0x0A15FE, 0x0D00, 0x0CFF}), LITERALS({0x0A15FC, 0x0d000000u, 0x0cff0000u})},
#endif
    /* --space-race */
#if defined(KUI_NATIVE_SPACE_RACE_FIT) && KUI_NATIVE_SPACE_RACE_FIT
    /* docs/cdda-looney-tunes-l1-spec.md 3.2: SPACERACE.BIN, the disc's
     * second program; the first pool request 290,880 bytes smaller. */
    {"T15108D   ", "V1.001", 'E', 2217196u, 0xbdded551u,
        "9183b340df1c1426fc6f3fcd98e15ed5623cb228b4f846f95b8b34cdb8b95c10",
        EDITS({0x068954, 0x8800, 0x17C0}, {0x068956, 0xFFFF, 0xFFFB}),
        LITERALS({0x068954, 0xffff8800u, 0xfffb17c0u})},
#endif
    /* --yamazaki */
#if defined(KUI_NATIVE_YAMAZAKI_FIT) && KUI_NATIVE_YAMAZAKI_FIT
    /* docs/cdda-yamazaki-study.md 7.2: the 3D work area 262,144 bytes smaller. */
    {"HDR-0050  ", "V1.005", 'J', 911140u, 0xd6a1cbd6u,
        "54361edb729359e9d9440fc14dccd87514f5556b666d13b99a45f2e756b7943c",
        EDITS({0x002182, 0x0040, 0x003C}), LITERALS({0x002180, 0x00400000u, 0x003c0000u})},
#endif
    /* --plasma-e */
    /* --sound-rows */
    /* --rogue-spear */
    /* --v-rally */
    /* --seventh-cross */
    /* --coaster2 */
#if defined(KUI_NATIVE_COASTER2_FIT) && KUI_NATIVE_COASTER2_FIT
    /* docs/cdda-jet-coaster-dream-2-study.md 8.2: the 3D vertex table 327,680
     * bytes smaller. */
    {"T41201M   ", "V1.003", 'J', 2162400u, 0x9cae595au,
        "461e34e7ce83593ce85c9fb050b23f5ea5572b5aa6c35cf0ff3a499ea9b322ad",
        EDITS({0x00022E, 0x003A, 0x0035}), LITERALS({0x00022C, 0x003a9800u, 0x00359800u})},
#endif
    /* --stunt-gp */
#if defined(KUI_NATIVE_STUNT_GP) && KUI_NATIVE_STUNT_GP
    /* docs/cdda-stunt-gp-study.md 4: the start-up's literal names the word
     * of the dead maths module; that word is the pool's new end word; the
     * controllers' send buffer lies between the two. */
    {"T22904D 50", "V1.001", 'E', 2290668u, 0x350c57b6u,
        "41de18ab9d084b65da714b2e1092fc39f446925f878a58fbe251d8a38c855dfc",
        EDITS({0x02C7E8, 0x500C, 0xF0BC}, {0x02C7EA, 0x8C0D, 0x8C23}, {0x22F0BC, 0xF3E4, 0x5420},
              {0x22F0BE, 0x8C23, 0x8C24}, {0x02EB04, 0xE64C, 0xF400}, {0x02EB06, 0x8C19, 0x8C23}),
        LITERALS({0x02C7E8, 0x8c0d500cu, 0x8c23f0bcu}, {0x22F0BC, 0x8c23f3e4u, 0x8c245420u},
                 {0x02EB04, 0x8c19e64cu, 0x8c23f400u}), .pad = 0x22F0BC},
#endif
    /* --large-fit */
#if defined(KUI_NATIVE_LARGE_FIT) && KUI_NATIVE_LARGE_FIT
    /* docs/cdda-large-programs-study.md 2.2: the world block, 9,000,000 to
     * 8,672,320 bytes, in the load routine's check and in the request. */
    {"T15003M   ", "V1.001", 'J', 4932582u, 0xd1f8f4f2u,
        "a8a0f37353f2f4e38eded816cff7bcc651aa70c3481fca3646029dfd42abbde2",
        EDITS({0x004266, 0x0089, 0x0084}, {0x034006, 0x0089, 0x0084}),
        LITERALS({0x004264, 9000000u, 8672320u}, {0x034004, 9000000u, 8672320u})},
#endif
};
#define SPEC_COUNT (sizeof spec / sizeof spec[0])

static uint32_t crc32(const uint8_t *p, size_t n) {
    uint32_t c = UINT32_MAX;
    while (n--) {
        c ^= *p++;
        for (int k = 0; k < 8; ++k) c = (c >> 1) ^ (0xedb88320u & (0u - (c & 1u)));
    }
    return c ^ UINT32_MAX;
}

static uint16_t word(const uint8_t *at) { return (uint16_t)(at[0] | at[1] << 8); }
static uint32_t long_word(const uint8_t *at) { return word(at) | (uint32_t)word(at + 2) << 16; }
static void put_word(uint8_t *at, uint16_t v) { at[0] = (uint8_t)v; at[1] = (uint8_t)(v >> 8); }

static void make_ip(uint8_t ip[256], const struct spec_entry *e) {
    memset(ip, ' ', 256);
    ip[0x30 + (e->area == 'J' ? 0 : e->area == 'U' ? 1 : 2)] = (uint8_t)e->area;
    memcpy(ip + 0x40, e->product, strlen(e->product));
    memcpy(ip + 0x4a, e->version, strlen(e->version));
}

/* The stage's whole decision: identify and read the expected halfwords in
 * the loaded file, then apply in the handoff. */
static bool stage(const uint8_t *ip, uint8_t *exec, uint32_t bytes, uint32_t crc) {
    const struct kui_game_vga_profile *p = kui_game_memory_fit_candidate(ip, bytes, crc);
    if (!p || !kui_game_memory_fit_expected(p, exec, bytes)) return false;
    return kui_game_memory_fit_apply(p, exec, bytes, crc);
}

/* The catalog's row for a spec entry: exactly one has its identity. */
static const struct kui_game_vga_profile *row_of(const struct spec_entry *e) {
    const struct kui_game_vga_profile *found = NULL;
    for (size_t i = 0; i < KUI_GAME_MEMORY_FIT_COUNT; ++i) {
        const struct kui_game_vga_profile *p = &kui_game_memory_fit_profiles[i];
        char product[11];
        size_t n = strlen(p->product);
        assert(n <= 10);
        memset(product, ' ', 10);
        memcpy(product, p->product, n);
        product[10] = 0;
        if (strcmp(product, e->product) || strcmp(p->version, e->version) || p->area != e->area ||
            p->bytes != e->bytes || p->crc != e->crc) continue;
        assert(!found);
        found = p;
    }
    if (!found) fprintf(stderr, "no row for %s %s, %u bytes\n", e->product, e->version, (unsigned)e->bytes);
    assert(found);
    return found;
}

/* What the stage finds for one entry's program under another entry's IP: the
 * other's row if both discs hold the same program, else nothing. */
static const struct kui_game_vga_profile *cross(const struct spec_entry *program, const struct spec_entry *ip) {
    return program->bytes == ip->bytes && program->crc == ip->crc ? row_of(ip) : NULL;
}

/* The catalog equals the spec, row by row and edit by edit: as many rows, and
 * each entry finds a row of its own. */
static void check_catalog(void) {
    if (KUI_GAME_MEMORY_FIT_COUNT != SPEC_COUNT)
        fprintf(stderr, "the catalog holds %zu rows, the spec %zu\n", KUI_GAME_MEMORY_FIT_COUNT, SPEC_COUNT);
    assert(KUI_GAME_MEMORY_FIT_COUNT == SPEC_COUNT);
    for (size_t i = 0; i < SPEC_COUNT; ++i) {
        const struct spec_entry *e = &spec[i];
        const struct kui_game_vga_profile *p = row_of(e);
        for (size_t j = 0; j < i; ++j) assert(row_of(&spec[j]) != p);
        assert(!p->sha256 && !p->adler && !p->spans && !p->span_count);
        assert(p->count == e->count);
        for (size_t k = 0; k < e->count; ++k) {
            assert(p->edits[k].offset == e->edits[k].offset);
            assert(p->edits[k].expected == e->edits[k].expected);
            assert(p->edits[k].replacement == e->edits[k].replacement);
        }
        /* The spec's 32-bit words are what its halfwords make of them. */
        for (size_t k = 0; k < e->literal_count; ++k) {
            const struct spec_literal *l = &e->literals[k];
            assert(!(l->at & 3u) && l->at <= e->bytes - 4u);
            for (unsigned half = 0; half < 2u; ++half) {
                uint16_t before = (uint16_t)(l->before >> 16 * half), after = before;
                for (size_t m = 0; m < e->count; ++m)
                    if (e->edits[m].offset == l->at + 2u * half) {
                        assert(e->edits[m].expected == before);
                        after = e->edits[m].replacement;
                    }
                assert(after == (uint16_t)(l->after >> 16 * half));
            }
        }
    }
}

/* One executable (synthetic or original) against its spec entry. */
static void check_entry(size_t index, const uint8_t *ip, const uint8_t *original, uint32_t crc,
        bool real) {
    const struct spec_entry *e = &spec[index];
    const struct kui_game_vga_profile *p = row_of(e);
    uint32_t n = e->bytes;
    uint8_t *x = malloc(n), *y = malloc(n);
    assert(x && y);
    assert(kui_game_memory_fit_candidate(ip, n, crc) == p);
    assert(kui_game_memory_fit_expected(p, original, n));

    /* Applied: exactly the listed halfwords change. */
    memcpy(x, original, n);
    assert(stage(ip, x, n, crc));
    for (uint32_t at = 0; at < n; at += 2) {
        size_t k = 0;
        while (k < e->count && e->edits[k].offset != at) ++k;
        if (k < e->count) {
            assert(word(original + at) == e->edits[k].expected);
            assert(word(x + at) == e->edits[k].replacement);
        } else {
            assert(word(x + at) == word(original + at));
        }
    }
    if (n & 1u) assert(x[n - 1] == original[n - 1]);
    if (real) {
        /* The program's own words before and after. */
        for (size_t k = 0; k < e->literal_count; ++k) {
            const struct spec_literal *l = &e->literals[k];
            assert(long_word(original + l->at) == l->before && long_word(x + l->at) == l->after);
        }
        /* The start-up's arithmetic from the new end word: the
         * pool's first byte 32 past its 32-byte unit, to 8D000000, and
         * behind the program. */
        if (e->pad) {
            const uint32_t end_word = long_word(x + e->pad);
            const uint32_t begin = (end_word | 0x80000000u) & ~31u;
            assert(begin == end_word && begin + 32u > 0x8c010000u + e->bytes);
        }
    }

    /* A non-matching IP field: product, version, area slot. */
    uint8_t other[256];
    const size_t fields[] = {0x40, 0x46, 0x49, 0x4a, 0x4f, 0x30 + (e->area == 'J' ? 0u : e->area == 'U' ? 1u : 2u)};
    for (size_t f = 0; f < sizeof fields / sizeof fields[0]; ++f) {
        memcpy(other, ip, 256);
        other[fields[f]] ^= 0x01;
        memcpy(x, original, n);
        assert(!stage(other, x, n, crc));
        assert(!memcmp(x, original, n));
    }
    /* Wrong size or CRC. */
    assert(!kui_game_memory_fit_candidate(ip, n - 2, crc));
    assert(!kui_game_memory_fit_candidate(ip, n + 2, crc));
    assert(!kui_game_memory_fit_candidate(ip, n, crc ^ 1u));
    memcpy(x, original, n);
    assert(!kui_game_memory_fit_apply(p, x, n, crc ^ 1u));
    assert(!memcmp(x, original, n));
    /* One wrong expected value: each site in turn, nothing written. */
    for (size_t k = 0; k < e->count; ++k) {
        memcpy(y, original, n);
        put_word(y + e->edits[k].offset, (uint16_t)(e->edits[k].expected ^ 0x0100u));
        memcpy(x, y, n);
        assert(!kui_game_memory_fit_expected(p, x, n));
        assert(!stage(ip, x, n, crc));
        assert(!memcmp(x, y, n));
        assert(!kui_game_memory_fit_apply(p, x, n, crc));
        assert(!memcmp(x, y, n));
    }
    free(x);
    free(y);
}

static void synthetic(void) {
    for (size_t i = 0; i < SPEC_COUNT; ++i) {
        const struct spec_entry *e = &spec[i];
        uint8_t ip[256], *x = malloc(e->bytes);
        assert(x);
        for (uint32_t at = 0; at < e->bytes; ++at) x[at] = (uint8_t)(at * 7u + i);
        for (size_t k = 0; k < e->count; ++k) put_word(x + e->edits[k].offset, e->edits[k].expected);
        make_ip(ip, e);
        /* The synthetic file stands in under the entry's CRC; the
         * stage passes the CRC it computed over the loaded file. */
        check_entry(i, ip, x, e->crc, false);
        /* Each entry matches only its own IP (or that of a disc with the
         * same program). */
        for (size_t j = 0; j < SPEC_COUNT; ++j) {
            uint8_t other[256];
            make_ip(other, &spec[j]);
            assert(kui_game_memory_fit_candidate(other, e->bytes, e->crc) == cross(e, &spec[j]));
        }
        free(x);
    }
    assert(!kui_game_memory_fit_candidate(NULL, spec[0].bytes, spec[0].crc));
    assert(!kui_game_memory_fit_apply(NULL, NULL, 0, 0));
}

static uint8_t *load(const char *path, size_t *bytes) {
    FILE *f = fopen(path, "rb");
    assert(f);
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *data = malloc(n ? (size_t)n : 1);
    assert(data && fread(data, 1, (size_t)n, f) == (size_t)n);
    fclose(f);
    *bytes = (size_t)n;
    return data;
}

static void hex(const uint8_t d[32], char out[65]) {
    for (int i = 0; i < 32; ++i) sprintf(out + 2 * i, "%02x", d[i]);
}

static void originals(char **paths) {
    uint8_t *exec[SPEC_COUNT], *ip[SPEC_COUNT];
    size_t bytes[SPEC_COUNT];
    uint32_t crc[SPEC_COUNT];
    for (size_t i = 0; i < SPEC_COUNT; ++i) {
        size_t ipn;
        exec[i] = load(paths[2 * i], &bytes[i]);
        ip[i] = load(paths[2 * i + 1], &ipn);
        assert(ipn >= 256 && bytes[i] == spec[i].bytes);
        struct kui_sha256 sha;
        uint8_t digest[32];
        char text[65];
        kui_sha256_init(&sha);
        kui_sha256_update(&sha, exec[i], bytes[i]);
        kui_sha256_digest(&sha, digest);
        hex(digest, text);
        assert(!strcmp(text, spec[i].sha));
        crc[i] = crc32(exec[i], bytes[i]);
        assert(crc[i] == spec[i].crc);
    }
    for (size_t i = 0; i < SPEC_COUNT; ++i) {
        check_entry(i, ip[i], exec[i], crc[i], true);
        /* Each file matches only its own entry, under any IP (or, under
         * the IP of a disc with the same program, that disc's). */
        for (size_t j = 0; j < SPEC_COUNT; ++j)
            assert(kui_game_memory_fit_candidate(ip[j], (uint32_t)bytes[i], crc[i]) == cross(&spec[i], &spec[j]));
        printf("original %s %s: %zu edits", spec[i].product, spec[i].version, spec[i].count);
        for (size_t k = 0; k < spec[i].literal_count; ++k)
            printf("%s %08X -> %08X", k ? "," : ", words", (unsigned)spec[i].literals[k].before,
                (unsigned)spec[i].literals[k].after);
        printf(", applied and refused as specified\n");
    }
    for (size_t i = 0; i < SPEC_COUNT; ++i) { free(exec[i]); free(ip[i]); }
}

int main(int argc, char **argv) {
    if (argc != 1 && argc != 1 + 2 * (int)SPEC_COUNT) {
        fprintf(stderr, "this catalog takes %zu programs, each with its IP.BIN, in this order:\n", SPEC_COUNT);
        for (size_t i = 0; i < SPEC_COUNT; ++i)
            fprintf(stderr, "  %s %s %c, %u bytes, CRC-32 %08X\n", spec[i].product, spec[i].version, spec[i].area,
                (unsigned)spec[i].bytes, (unsigned)spec[i].crc);
        return 2;
    }
    check_catalog();
    synthetic();
    if (argc > 1) originals(argv + 1);
    else printf("originals not supplied: synthetic cases only\n");
    printf("game memory fit: ok\n");
    return 0;
}
