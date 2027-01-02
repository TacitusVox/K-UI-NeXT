/* SPDX-License-Identifier: GPL-3.0-only */
/* docs/pal-60hz-tv-catalog.md, check 1. Synthetic cases always run. With
 * the four optional arguments (Giga Wing 1ST_READ.BIN and IP.BIN, Monaco
 * 1ST_READ.BIN and IP.BIN; the owner's files, never committed) it also runs
 * the original-backed cases.
 * Built with -DKUI_NATIVE_SPEED_DEVILS_FIT=1 (docs/cdda-speed-devils-music-study.md
 * 7.3) the catalog also holds Speed Devils PAL's row; the arguments are then
 * six: the four above, then its 1ST_READ.BIN and IP.BIN. Likewise
 * -DKUI_NATIVE_RALLY_EUROPE=1 and South Park Rally PAL
 * (docs/cdda-south-park-lock.md), and -DKUI_NATIVE_ROGUE_SPEAR_TV60=1 and
 * Rogue Spear PAL, RELEASE.BIN (docs/wince-pal-60hz.md). "-" for both of a game's files leaves its
 * original out; the output says so. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/game_tv60.h"
#include "kui/hash.h"

/* The spec's tables, written out independently of the catalog. */
struct spec_edit { uint32_t offset; uint16_t expected, replacement; };
struct spec_entry {
    const char *product, *version; char area; uint32_t bytes, crc; const char *sha;
    const struct spec_edit *edits; size_t count;
};
static const struct spec_edit spec_giga[] = {{0x01D400, 0xE43A, 0xE438}, {0x01D402, 0xE33A, 0xE338}};
static const struct spec_edit spec_monaco[] = {
    {0x0BED7E, 0x8832, 0x88FF}, {0x0FCE5A, 0x8B51, 0x0009}, {0x0F61E6, 0x8B02, 0x0009}};
#if defined(KUI_NATIVE_SPEED_DEVILS_FIT) && KUI_NATIVE_SPEED_DEVILS_FIT
static const struct spec_edit spec_speed_devils[] = {{0x06DF7E, 0x6430, 0xE401}};
#endif
#if defined(KUI_NATIVE_RALLY_EUROPE) && KUI_NATIVE_RALLY_EUROPE
static const struct spec_edit spec_rally[] = {{0x09EBE0, 0xE002, 0xE001}};
#endif
#if defined(KUI_NATIVE_ROGUE_SPEAR_TV60) && KUI_NATIVE_ROGUE_SPEAR_TV60
static const struct spec_edit spec_rogue[] = {{0x202380, 0xE072, 0xE030}, {0x2023BE, 0xE472, 0xE430}};
#endif
static const struct spec_entry spec[] = {
    {"T7008D  50", "V1.000", 'E', 1551232u, 0xf9217d1du,
        "c100cf78ffbad77407fd1a29f0d002f0c9827f2d5fc7828dcc203c651b04c240", spec_giga, 2},
    {"T-45006D50", "V1.002", 'E', 2092772u, 0x1679bbc1u,
        "daa1baecf40a2358b79934a050615ec5601ef0c708c68f196d3749cb020e63ad", spec_monaco, 3},
#if defined(KUI_NATIVE_SPEED_DEVILS_FIT) && KUI_NATIVE_SPEED_DEVILS_FIT
    {"T17702D 50", "V1.004", 'E', 3565030u, 0x18eb83dau,
        "4604500e26b36421eb152d0cabd6415a761c4c7a99f9b695de32db75c63cbe3a", spec_speed_devils, 1},
#endif
#if defined(KUI_NATIVE_RALLY_EUROPE) && KUI_NATIVE_RALLY_EUROPE
    {"T-8112D-50", "V1.001", 'E', 1184772u, 0x5577bbf5u,
        "e3db6d0aa0cb10c96d0ea62f82a912d1dd61847dac497f3c3f2ac3ad7431ce4e", spec_rally, 1},
#endif
#if defined(KUI_NATIVE_ROGUE_SPEAR_TV60) && KUI_NATIVE_ROGUE_SPEAR_TV60
    {"T45002D-05", "V1.001", 'E', 3215524u, 0xcda7d79cu,
        "d9211e593ed376aa9f655b22069fffdeb884e29223afba2e0180bd07e881121d", spec_rogue, 2},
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

static const uint8_t jp[5] = {'0','0','0','0','0'}, us[5] = {'0','0','1','1','0'},
    eu[5] = {'0','0','2','1','1'}, blank[5] = {0xff,0xff,0xff,0xff,0xff}, zero[5];
/* PCTRA with PA8/PA9 as inputs, and PDTRA for each cable code. */
static uint16_t cable(unsigned code) { return (uint16_t)(0x00ffu | code << 8); }

/* The stage's whole decision: identify, then apply only on APPLY. */
static bool stage(const uint8_t *ip, uint8_t *exec, uint32_t bytes, uint32_t crc,
        uint32_t pctra, uint16_t pdtra, const uint8_t region[5]) {
    const struct kui_game_vga_profile *p = kui_game_tv60_candidate(ip, bytes, crc);
    bool tv = kui_game_tv60_cable_is_tv(pctra, pdtra);
    if (kui_game_tv60_decide(p, tv, region) != KUI_GAME_TV60_APPLY) return false;
    return kui_game_tv60_apply(p, exec, bytes, crc);
}

/* The catalog equals the spec, entry by entry and edit by edit. */
static void check_catalog(void) {
    assert(KUI_GAME_TV60_COUNT == SPEC_COUNT);
    for (size_t i = 0; i < SPEC_COUNT; ++i) {
        const struct kui_game_vga_profile *p = &kui_game_tv60_profiles[i];
        const struct spec_entry *e = &spec[i];
        assert(!strcmp(p->product, e->product) && !strcmp(p->version, e->version));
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

static void check_conditions(void) {
    assert(!kui_game_tv60_cable_is_tv(0, cable(0)));            /* VGA */
    assert(!kui_game_tv60_cable_is_tv(0, cable(1)));            /* unknown */
    assert(kui_game_tv60_cable_is_tv(0, cable(2)));             /* RGB */
    assert(kui_game_tv60_cable_is_tv(0, cable(3)));             /* composite */
    assert(!kui_game_tv60_cable_is_tv(0x00010000u, cable(3)));  /* PA8 an output */
    assert(!kui_game_tv60_cable_is_tv(0x00040000u, cable(2)));  /* PA9 an output */
    assert(kui_game_tv60_region_ntsc(jp) && kui_game_tv60_region_ntsc(us));
    assert(!kui_game_tv60_region_ntsc(eu) && !kui_game_tv60_region_ntsc(blank) &&
        !kui_game_tv60_region_ntsc(zero));
    const struct kui_game_vga_profile *p = &kui_game_tv60_profiles[0];
    assert(kui_game_tv60_decide(NULL, true, us) == KUI_GAME_TV60_NONE);
    assert(kui_game_tv60_decide(p, false, us) == KUI_GAME_TV60_NONE);
    assert(kui_game_tv60_decide(p, true, us) == KUI_GAME_TV60_APPLY);
    assert(kui_game_tv60_decide(p, true, jp) == KUI_GAME_TV60_APPLY);
    assert(kui_game_tv60_decide(p, true, eu) == KUI_GAME_TV60_NOT_NTSC);
    assert(kui_game_tv60_decide(p, true, blank) == KUI_GAME_TV60_NOT_NTSC);
}

/* One executable (synthetic or original) against its spec entry. */
static void check_entry(size_t index, const uint8_t *ip, const uint8_t *original, uint32_t crc) {
    const struct spec_entry *e = &spec[index];
    uint32_t n = e->bytes;
    uint8_t *x = malloc(n), *y = malloc(n);
    assert(x && y);
    assert(kui_game_tv60_candidate(ip, n, crc) == &kui_game_tv60_profiles[index]);

    /* Applied: exactly the listed halfwords change. */
    memcpy(x, original, n);
    assert(stage(ip, x, n, crc, 0, cable(3), us));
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
    memcpy(x, original, n);
    assert(stage(ip, x, n, crc, 0, cable(2), jp));

    /* Every other case writes nothing. */
    const struct { uint32_t pctra; uint16_t pdtra; const uint8_t *region; } none[] = {
        {0, cable(0), us}, {0, cable(1), us}, {0x00050000u, cable(3), us},
        {0, cable(3), eu}, {0, cable(3), blank}, {0, cable(2), zero},
    };
    for (size_t c = 0; c < sizeof none / sizeof none[0]; ++c) {
        memcpy(x, original, n);
        assert(!stage(ip, x, n, crc, none[c].pctra, none[c].pdtra, none[c].region));
        assert(!memcmp(x, original, n));
    }
    /* A non-matching IP field: product, version, area slot. */
    uint8_t other[256];
    const size_t fields[] = {0x40, 0x49, 0x4a, 0x4f, 0x32};
    for (size_t f = 0; f < sizeof fields / sizeof fields[0]; ++f) {
        memcpy(other, ip, 256);
        other[fields[f]] ^= 0x01;
        memcpy(x, original, n);
        assert(!stage(other, x, n, crc, 0, cable(3), us));
        assert(!memcmp(x, original, n));
    }
    /* Wrong size or CRC. */
    assert(!kui_game_tv60_candidate(ip, n - 2, crc));
    assert(!kui_game_tv60_candidate(ip, n, crc ^ 1u));
    /* One wrong expected value: each site in turn, nothing else written. */
    for (size_t k = 0; k < e->count; ++k) {
        memcpy(y, original, n);
        put_word(y + e->edits[k].offset, (uint16_t)(e->edits[k].expected ^ 0x0100u));
        memcpy(x, y, n);
        assert(!stage(ip, x, n, crc, 0, cable(3), us));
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
        /* Each entry matches only its own IP. */
        for (size_t j = 0; j < SPEC_COUNT; ++j) {
            uint8_t other[256];
            make_ip(other, &spec[j]);
            assert((kui_game_tv60_candidate(other, e->bytes, e->crc) != NULL) == (i == j));
        }
        free(x);
    }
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
        exec[i] = ip[i] = NULL;
        if (!strcmp(paths[2 * i], "-") && !strcmp(paths[2 * i + 1], "-")) {
            printf("original %s %s: not supplied\n", spec[i].product, spec[i].version);
            continue;
        }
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
        if (!exec[i]) continue;
        check_entry(i, ip[i], exec[i], crc[i]);
        /* Each file matches only its own entry, under any IP. */
        for (size_t j = 0; j < SPEC_COUNT; ++j)
            if (ip[j]) assert((kui_game_tv60_candidate(ip[j], (uint32_t)bytes[i], crc[i]) != NULL) == (i == j));
        printf("original %s %s: %zu edits, applied and refused as specified\n",
            spec[i].product, spec[i].version, spec[i].count);
    }
    for (size_t i = 0; i < SPEC_COUNT; ++i) { free(exec[i]); free(ip[i]); }
}

int main(int argc, char **argv) {
    assert(argc == 1 || argc == 1 + 2 * (int)SPEC_COUNT);
    check_catalog();
    check_conditions();
    synthetic();
    if (argc > 1) originals(argv + 1);
    else printf("originals not supplied: synthetic cases only\n");
    printf("game tv60: ok\n");
    return 0;
}
