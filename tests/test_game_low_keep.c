/* SPDX-License-Identifier: GPL-3.0-only */
/* docs/freestyle-low-keep-spec.md, checks 2 and 3. Synthetic cases always
 * run. With the two optional arguments (Freestyle Scooter PAL 1ST_READ.BIN
 * and IP.BIN; the owner's files, never committed) it also runs the
 * original-backed case. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/game_low_keep.h"
#include "kui/hash.h"

/* The spec's table, written out independently of the catalog. */
struct spec_edit { uint32_t offset; uint16_t expected, replacement; };
struct spec_entry {
    const char *product, *version; char area; uint32_t bytes, crc; const char *sha;
    const struct spec_edit *edits; size_t count;
};
/* 8C0A4760's call of the game's fill routine: jsr @r1 -> nop. With
 * KUI_LOW_KEEP_VBLANK (docs/cdda-freestyle-study.md 6.2) also the V-blank
 * callback's store at 8C0AA350: mov.b r9,@(r0,r1) -> nop. */
static const struct spec_edit spec_freestyle_pal[] = {{0x09476C, 0x410B, 0x0009},
#if KUI_LOW_KEEP_VBLANK
    {0x09A350, 0x0194, 0x0009},
#endif
};
static const struct spec_entry spec[] = {
    {"T40214D 50", "V1.000", 'E', 849824u, 0xe3bbd1f1u,
        "b93aa97ddd23016fa8b9b9d59e14792e10f38ffa36747e86b381abac4aabec9c",
        spec_freestyle_pal, sizeof spec_freestyle_pal / sizeof spec_freestyle_pal[0]},
#if KUI_LOW_KEEP_RAZOR_US
    /* Razor Freestyle Scooter (US): the same program under its own IP. */
    {"T40219N   ", "V1.000", 'U', 849824u, 0xe3bbd1f1u,
        "b93aa97ddd23016fa8b9b9d59e14792e10f38ffa36747e86b381abac4aabec9c",
        spec_freestyle_pal, sizeof spec_freestyle_pal / sizeof spec_freestyle_pal[0]},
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
static void put_word(uint8_t *at, uint16_t v) { at[0] = (uint8_t)v; at[1] = (uint8_t)(v >> 8); }

static void make_ip(uint8_t ip[256], const struct spec_entry *e) {
    memset(ip, ' ', 256);
    ip[0x30 + (e->area == 'J' ? 0 : e->area == 'U' ? 1 : 2)] = (uint8_t)e->area;
    memcpy(ip + 0x40, e->product, strlen(e->product));
    memcpy(ip + 0x4a, e->version, strlen(e->version));
}

/* The stage line, built as native_low_keep_identify builds it. */
static size_t stage_line(const uint8_t *ip, bool ok, char line[64]) {
    const char *head = ok ? "LOW AREA KEPT: " : "LOW AREA KEPT: NOT APPLIED - ";
    size_t n = 0;
    while (head[n]) { line[n] = head[n]; ++n; }
    for (unsigned i = 0; i < 10; ++i) line[n++] = (char)ip[0x40 + i];
    while (n && line[n - 1] == ' ') --n;
    line[n] = 0;
    return n;
}

/* The stage's whole decision: identify and read the expected halfwords in
 * the loaded file, then apply in the handoff. */
static bool stage(const uint8_t *ip, uint8_t *exec, uint32_t bytes, uint32_t crc) {
    const struct kui_game_vga_profile *p = kui_game_low_keep_candidate(ip, bytes, crc);
    if (!p || !kui_game_low_keep_expected(p, exec, bytes)) return false;
    return kui_game_low_keep_apply(p, exec, bytes, crc);
}

/* The catalog equals the spec, entry by entry and edit by edit. */
static void check_catalog(void) {
    assert(KUI_GAME_LOW_KEEP_COUNT == SPEC_COUNT);
    for (size_t i = 0; i < SPEC_COUNT; ++i) {
        const struct kui_game_vga_profile *p = &kui_game_low_keep_profiles[i];
        const struct spec_entry *e = &spec[i];
        char product[11];
        size_t n = strlen(p->product);
        assert(n <= 10);
        memset(product, ' ', 10);
        memcpy(product, p->product, n);
        product[10] = 0;
        assert(!strcmp(product, e->product) && !strcmp(p->version, e->version));
        assert(p->area == e->area && p->bytes == e->bytes && p->crc == e->crc);
        assert(!p->sha256 && !p->adler && !p->spans && !p->span_count);
        assert(p->count == e->count);
        for (size_t k = 0; k < e->count; ++k) {
            assert(p->edits[k].offset == e->edits[k].offset);
            assert(p->edits[k].expected == e->edits[k].expected);
            assert(p->edits[k].replacement == e->edits[k].replacement);
        }
    }
}

/* One executable (synthetic or original) against its spec entry. */
static void check_entry(size_t index, const uint8_t *ip, const uint8_t *original, uint32_t crc) {
    const struct spec_entry *e = &spec[index];
    const struct kui_game_vga_profile *p = &kui_game_low_keep_profiles[index];
    uint32_t n = e->bytes;
    uint8_t *x = malloc(n), *y = malloc(n);
    char line[64];
    assert(x && y);
    assert(kui_game_low_keep_candidate(ip, n, crc) == p);
    assert(kui_game_low_keep_expected(p, original, n));

    /* Applied: exactly the listed halfwords change. */
    memcpy(x, original, n);
    assert(stage(ip, x, n, crc));
    size_t changed = 0;
    for (uint32_t at = 0; at < n; at += 2) {
        size_t k = 0;
        while (k < e->count && e->edits[k].offset != at) ++k;
        if (k < e->count) {
            assert(word(original + at) == e->edits[k].expected);
            assert(word(x + at) == e->edits[k].replacement);
            ++changed;
        } else {
            assert(word(x + at) == word(original + at));
        }
    }
    assert(changed == e->count);
    if (n & 1u) assert(x[n - 1] == original[n - 1]);
    char want[64];
    snprintf(want, sizeof want, "LOW AREA KEPT: %s", p->product);
    assert(stage_line(ip, true, line) == strlen(want) && !strcmp(line, want));
    snprintf(want, sizeof want, "LOW AREA KEPT: NOT APPLIED - %s", p->product);
    assert(stage_line(ip, false, line) == strlen(want) && !strcmp(line, want));

    /* A non-matching IP field: product, version, area slot. */
    uint8_t other[256];
    const size_t fields[] = {0x40, 0x46, 0x49, 0x4a, 0x4f, 0x30 + (e->area == 'J' ? 0u : e->area == 'U' ? 1u : 2u)};
    for (size_t f = 0; f < sizeof fields / sizeof fields[0]; ++f) {
        memcpy(other, ip, 256);
        other[fields[f]] ^= 0x01;
        memcpy(x, original, n);
        assert(!kui_game_low_keep_candidate(other, n, crc));
        assert(!stage(other, x, n, crc));
        assert(!memcmp(x, original, n));
    }
    /* Wrong size or CRC. */
    assert(!kui_game_low_keep_candidate(ip, n - 2, crc));
    assert(!kui_game_low_keep_candidate(ip, n + 2, crc));
    assert(!kui_game_low_keep_candidate(ip, n, crc ^ 1u));
    memcpy(x, original, n);
    assert(!kui_game_low_keep_apply(p, x, n, crc ^ 1u));
    assert(!memcmp(x, original, n));
    /* One wrong expected value: NOT APPLIED, nothing written. */
    for (size_t k = 0; k < e->count; ++k) {
        memcpy(y, original, n);
        put_word(y + e->edits[k].offset, (uint16_t)(e->edits[k].expected ^ 0x0100u));
        memcpy(x, y, n);
        assert(kui_game_low_keep_candidate(ip, n, crc) == p);
        assert(!kui_game_low_keep_expected(p, x, n));
        assert(!stage(ip, x, n, crc));
        assert(!memcmp(x, y, n));
        assert(!kui_game_low_keep_apply(p, x, n, crc));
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
        check_entry(i, ip, x, e->crc);
        free(x);
    }
    assert(!kui_game_low_keep_candidate(NULL, spec[0].bytes, spec[0].crc));
    assert(!kui_game_low_keep_apply(NULL, NULL, 0, 0));
    assert(!kui_game_low_keep_expected(NULL, NULL, 0));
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
    for (size_t i = 0; i < SPEC_COUNT; ++i) {
        size_t bytes, ipn;
        uint8_t *exec = load(paths[2 * i], &bytes), *ip = load(paths[2 * i + 1], &ipn);
        assert(ipn >= 256 && bytes == spec[i].bytes);
        struct kui_sha256 sha;
        uint8_t digest[32];
        char text[65];
        kui_sha256_init(&sha);
        kui_sha256_update(&sha, exec, bytes);
        kui_sha256_digest(&sha, digest);
        hex(digest, text);
        assert(!strcmp(text, spec[i].sha));
        uint32_t crc = crc32(exec, bytes);
        assert(crc == spec[i].crc);
        check_entry(i, ip, exec, crc);
        for (size_t k = 0; k < spec[i].count; ++k)
            printf("original %s %s: halfword at 0x%06x 0x%04x -> 0x%04x, nothing else differs\n",
                spec[i].product, spec[i].version, spec[i].edits[k].offset,
                spec[i].edits[k].expected, spec[i].edits[k].replacement);
        free(exec);
        free(ip);
    }
}

int main(int argc, char **argv) {
    assert(argc == 1 || argc == 1 + 2 * (int)SPEC_COUNT);
    check_catalog();
    synthetic();
    if (argc > 1) originals(argv + 1);
    else printf("originals not supplied: synthetic cases only\n");
    printf("game low keep: ok\n");
    return 0;
}
