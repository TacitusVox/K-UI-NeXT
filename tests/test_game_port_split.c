/* SPDX-License-Identifier: GPL-3.0-only */
/* docs/cdda-stream-ports-spec.md, check 6.1. Synthetic cases always run.
 * With a 1ST_READ.BIN and an IP.BIN for each row of the spec's table, in
 * the table's order (the owner's files, never committed), it also runs the
 * original-backed cases. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/game_port_split.h"
#include "kui/hash.h"

/* The spec's section 3, written out independently of the catalog. */
struct spec_row {
    const char *product, *version; char area; uint32_t bytes, crc; const char *sha;
    uint32_t first;       /* the call's first changed instruction */
    uint32_t voices[3];   /* Bangai-O's three: new sounds a frame, the first
                           * direct pair, the rotation's length (0: none) */
};
static const struct spec_row spec[] = {
    {"T41202M   ", "V1.005", 'J', 1492928u, 0x95b30df7u,
        "a029c1281c55d11cd176c3a93e64037f0769bcb43d46bc946d3151b50127ba08", 0x003EA2, {0, 0, 0}},
    {"T44903D 50", "V1.002", 'E', 1135424u, 0x08724eb5u,
        "edfdc360bda334beda6786785fa1f1368b94faf369fd992676cc300ed38761ec", 0x010BC6, {0, 0, 0}},
    {"T15128N   ", "V1.002", 'U', 1028672u, 0xdd2a8b75u,
        "3f88677f5add4044174ec05b83a348ada24fe4ceeec196bf84fb978584f42c09", 0x01066A, {0, 0, 0}},
    {"T41201M   ", "V1.003", 'J', 2162400u, 0x9cae595au,
        "461e34e7ce83593ce85c9fb050b23f5ea5572b5aa6c35cf0ff3a499ea9b322ad", 0x016862, {0, 0, 0}},
    {"T38702M   ", "V1.003", 'J', 559616u, 0x971d106cu,
        "22463e951e824e90cadc9462cdf9e3c7b2ecbc557882ee8bee588116465fa140", 0x04055C,
        {0x040652, 0x0406D4, 0x04081C}},
    {"T7011D  50", "V1.001", 'E', 564160u, 0xc987ea8cu,
        "299282200c2558beb95a03a6ebf0834cc9f9229881f8568d2affe2ff3402a715", 0x0415F0,
        {0x0416E6, 0x041768, 0x0418B0}},
    {"T40217N   ", "V1.001", 'U', 564160u, 0x9afc1e31u,
        "8e0dbca43f5e68c28f77572b4c0ba9abe8717e15e1952174bb7e68bb83701459", 0x041430,
        {0x041526, 0x0415A8, 0x0416F0}},
    {"T2204M    ", "V1.004", 'J', 1650382u, 0x0c19faeau,
        "4526090cb90840370518beb404fe1ec45c6aa20ef0247c46134573a595a969bf", 0x038684, {0, 0, 0}},
    {"T40208N   ", "V1.001", 'U', 535880u, 0xff1143d5u,
        "8daa659f15e1ad90bee424211cefc47bb7e4eda710ab7b74a4ab8f590e391ea3", 0x03875E, {0, 0, 0}},
    /* docs/cdda-stunt-gp-study.md 6.2, with KUI_NATIVE_STUNT_GP. */
    {"T22904D 50", "V1.001", 'E', 2290668u, 0x350c57b6u,
        "41de18ab9d084b65da714b2e1092fc39f446925f878a58fbe251d8a38c855dfc", 0x050538, {0, 0, 0}},
    /* docs/cdda-fire-pro-wrestling-d.md, with KUI_NATIVE_FIRE_PRO. */
    {"T18805M   ", "V1.002", 'J', 1653248u, 0xba71a856u,
        "d55fa6574cef56cea4c311ab234c3abb53a055766e349292effd12727e704bbf", 0x031BBC, {0, 0, 0}},
};
#define SPEC_COUNT (sizeof spec / sizeof spec[0])
#define MAX_EDITS 6u
#define BANGAI_O_US 6u
#define MH2_JP 7u
#define MAGFORCE_US 8u
#define STUNT_GP_EU 9u
#define FIRE_PRO_JP 10u

/* The call's three edits, at first, first + 2 and first + 6 (the jsr at
 * first + 4 is not edited): one-shot ports, stream ports, MIDI voices. */
static const struct { uint32_t at; uint16_t expected, written; } call_edits[] = {
    {0, 0xE540, 0xE53E}, {2, 0xE600, 0xE602}, {6, 0x6463, 0xE400},
};
/* Bangai-O's three: mov #29,r3; add #29,r2; mov #29,r0, each 29 to 28. */
static const struct { uint16_t expected, written; } voice_edits[] = {
    {0xE31D, 0xE31C}, {0x721D, 0x721C}, {0xE01D, 0xE01C},
};

/* A row's edits, from section 3's tables. */
static size_t spec_edits(const struct spec_row *r, struct kui_game_vga_edit out[MAX_EDITS]) {
    if (r == &spec[MAGFORCE_US]) {
        out[0] = (struct kui_game_vga_edit){r->first, 0xE320, 0xE31E};
        out[1] = (struct kui_game_vga_edit){0x038792, 0x8801, 0xC8FE};
        return 2;
    }
    if (r == &spec[STUNT_GP_EU]) {
        out[0] = (struct kui_game_vga_edit){r->first, 0xE540, 0xE53E};
        return 1;
    }
    if (r == &spec[FIRE_PRO_JP]) {
        out[0] = (struct kui_game_vga_edit){r->first, 0xE600, 0xE602};
        out[1] = (struct kui_game_vga_edit){0x031BC2, 0xE428, 0xE426};
        return 2;
    }
    if (r == &spec[MH2_JP]) {
        out[0] = (struct kui_game_vga_edit){r->first, 0xE600, 0xE602};
        return 1;
    }
    size_t n = 0;
    for (size_t k = 0; k < 3; ++k)
        out[n++] = (struct kui_game_vga_edit){r->first + call_edits[k].at, call_edits[k].expected,
            call_edits[k].written};
    if (r->voices[0])
        for (size_t k = 0; k < 3; ++k)
            out[n++] = (struct kui_game_vga_edit){r->voices[k], voice_edits[k].expected, voice_edits[k].written};
    return n;
}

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

static void make_ip(uint8_t ip[256], const struct spec_row *r) {
    memset(ip, ' ', 256);
    ip[0x30 + (r->area == 'J' ? 0 : r->area == 'U' ? 1 : 2)] = (uint8_t)r->area;
    memcpy(ip + 0x40, r->product, strlen(r->product));
    memcpy(ip + 0x4a, r->version, strlen(r->version));
}

/* The stage's whole decision: identify and read the expected halfwords in
 * the loaded file, then apply in the handoff. */
static bool stage(const uint8_t *ip, uint8_t *exec, uint32_t bytes, uint32_t crc) {
    const struct kui_game_vga_profile *p = kui_game_port_split_candidate(ip, bytes, crc);
    if (!p || !kui_game_port_split_expected(p, exec, bytes)) return false;
    return kui_game_port_split_apply(p, exec, bytes, crc);
}

/* The table: the catalog equals the spec, row by row and edit by edit. */
static void check_catalog(void) {
    assert(KUI_GAME_PORT_SPLIT_COUNT == SPEC_COUNT);
    for (size_t i = 0; i < SPEC_COUNT; ++i) {
        const struct kui_game_vga_profile *p = &kui_game_port_split_profiles[i];
        const struct spec_row *r = &spec[i];
        char product[11];
        size_t n = strlen(p->product);
        assert(n <= 10);
        memset(product, ' ', 10);
        memcpy(product, p->product, n);
        product[10] = 0;
        assert(!strcmp(product, r->product) && !strcmp(p->version, r->version));
        assert(p->area == r->area && p->bytes == r->bytes && p->crc == r->crc);
        assert(!p->sha256 && !p->adler && !p->spans && !p->span_count);
        struct kui_game_vga_edit e[MAX_EDITS];
        size_t count = spec_edits(r, e);
        assert(p->count == count);
        for (size_t k = 0; k < count; ++k) {
            assert(p->edits[k].offset == e[k].offset);
            assert(p->edits[k].expected == e[k].expected);
            assert(p->edits[k].replacement == e[k].replacement);
        }
    }
}

/* The meaning, read in the catalog itself. */
static void check_meaning(void) {
    for (size_t i = 0; i < KUI_GAME_PORT_SPLIT_COUNT; ++i) {
        const struct kui_game_vga_profile *p = &kui_game_port_split_profiles[i];
        if (i == MH2_JP) {
            assert(p->count == 1 && p->edits[0].offset == 0x038684);
            assert(p->edits[0].expected == 0xE600 && p->edits[0].replacement == 0xE602);
        } else if (i == MAGFORCE_US) {
            assert(p->count == 2 && p->edits[0].replacement == 0xE31E);
            for (unsigned flag = 0; flag < 256; ++flag)
                assert((!(flag & (p->edits[1].replacement & 255u))) == (flag < 2u));
        } else if (i == STUNT_GP_EU) {
            assert(p->count == 1 && p->edits[0].offset == 0x050538);
            assert(p->edits[0].expected == 0xE540 && p->edits[0].replacement == 0xE53E);
        } else if (i == FIRE_PRO_JP) {
            /* 40 music voices give the two streams: 38 + 24 + 2 = 64. */
            assert(p->count == 2 && p->edits[0].replacement == 0xE602 && p->edits[1].replacement == 0xE426);
            assert((p->edits[1].replacement & 255u) + 24u + (p->edits[0].replacement & 255u) == 64u);
        } else assert(p->count == 3 || p->count == 6);
        uint32_t o = p->edits[0].offset;
        for (size_t k = 0; i < MH2_JP && k < 3; ++k) {
            assert(p->edits[k].offset == o + call_edits[k].at);
            assert(p->edits[k].expected == call_edits[k].expected);
            assert(p->edits[k].replacement == call_edits[k].written);
        }
        /* Six only in a Bangai-O row, with its three words. */
        assert((p->count == 6) == (!strcmp(p->product, "T38702M") || !strcmp(p->product, "T7011D  50") ||
            !strcmp(p->product, "T40217N")));
        for (size_t k = 3; k < p->count; ++k) {
            assert(p->edits[k].expected == voice_edits[k - 3].expected);
            assert(p->edits[k].replacement == voice_edits[k - 3].written);
        }
        for (size_t k = 0; k < p->count; ++k) {
            const struct kui_game_vga_edit *e = &p->edits[k];
            assert(!(e->offset & 1u) && e->offset <= p->bytes - 2u);
            assert(!k || e->offset > p->edits[k - 1].offset);
            assert(e->replacement != e->expected);
        }
        for (size_t j = 0; j < i; ++j) {
            const struct kui_game_vga_profile *q = &kui_game_port_split_profiles[j];
            assert(strcmp(p->product, q->product) || strcmp(p->version, q->version) ||
                p->area != q->area || p->bytes != q->bytes || p->crc != q->crc);
        }
    }
}

/* One executable (synthetic or original) against its row. */
static void check_entry(size_t index, const uint8_t *ip, const uint8_t *original, uint32_t crc,
        bool real) {
    const struct spec_row *r = &spec[index];
    const struct kui_game_vga_profile *p = &kui_game_port_split_profiles[index];
    struct kui_game_vga_edit e[MAX_EDITS];
    size_t count = spec_edits(r, e);
    uint32_t n = r->bytes;
    uint8_t *x = malloc(n), *y = malloc(n);
    assert(x && y);
    assert(kui_game_port_split_candidate(ip, n, crc) == p);
    assert(kui_game_port_split_expected(p, original, n));

    /* Applied: exactly the listed halfwords change. */
    memcpy(x, original, n);
    assert(stage(ip, x, n, crc));
    for (uint32_t at = 0; at + 1 < n; at += 2) {
        size_t k = 0;
        while (k < count && e[k].offset != at) ++k;
        if (k < count) {
            assert(word(original + at) == e[k].expected);
            assert(word(x + at) == e[k].replacement);
        } else {
            assert(word(x + at) == word(original + at));
        }
    }
    if (n & 1u) assert(x[n - 1] == original[n - 1]);
    if (real && index == MAGFORCE_US) {
        assert(word(original + 0x038762) == 0xEE0C && word(x + 0x03875E) == 0xE31E);
        assert(word(original + 0x038784) == 0xEE0C && word(original + 0x038786) == 0xE020);
        assert(word(original + 0x038790) == 0x600C && word(x + 0x038792) == 0xC8FE);
        assert(word(original + 0x038794) == 0x8B0B && word(original + 0x0387B0) == 0xE020);
    } else if (real && index == MH2_JP) {
        const uint8_t *c = original + r->first - 2;
        assert(word(c) == 0xD052 && word(c+2) == 0xE600 && word(c+4) == 0xE520 &&
               word(c+6) == 0x400B && word(c+8) == 0xE408);
        assert(word(x + r->first) == 0xE602);
    } else if (real && index == STUNT_GP_EU) {
        /* The picker's count, mov #64,r5 to mov #62,r5. Its loop reads it
         * twice: cmp/hs r5,r2 (the port's wrap) and cmp/hs r5,r6 (the end). */
        assert(word(original + r->first) == 0xE540 && word(x + r->first) == 0xE53E);
        assert(word(original + r->first + 0x18) == 0x3252 && word(original + r->first + 0x22) == 0x3652);
    } else if (real && index == FIRE_PRO_JP) {
        /* mov #24,r5 before; mov.l split,r3; jsr @r3; mov #40,r4 to #38. */
        const uint8_t *c = original + r->first;
        assert(word(c - 4) == 0xE518 && word(c) == 0xE600 && (word(c + 2) & 0xFF00u) == 0xD300u &&
            word(c + 4) == 0x430B && word(c + 6) == 0xE428);
        assert(word(x + r->first) == 0xE602 && word(x + r->first + 6) == 0xE426);
    } else if (real) {
        /* The call, from two bytes before the first edit: mov.l split,r2;
         * mov #62,r5; mov #2,r6; jsr @r2; mov #0,r4 (before: #64, #0, r6). */
        const uint8_t *c = original + r->first - 2, *d = x + r->first - 2;
        assert((word(c) & 0xFF00u) == 0xD200u && word(c + 2) == 0xE540 && word(c + 4) == 0xE600 &&
            word(c + 6) == 0x420B && word(c + 8) == 0x6463);
        assert((word(d) & 0xFF00u) == 0xD200u && word(d + 2) == 0xE53E && word(d + 4) == 0xE602 &&
            word(d + 6) == 0x420B && word(d + 8) == 0xE400);
    }

    /* A non-matching IP field: product, version, area slot. */
    uint8_t other[256];
    const size_t fields[] = {0x40, 0x46, 0x49, 0x4a, 0x4f, 0x30 + (r->area == 'J' ? 0u : r->area == 'U' ? 1u : 2u)};
    for (size_t f = 0; f < sizeof fields / sizeof fields[0]; ++f) {
        memcpy(other, ip, 256);
        other[fields[f]] ^= 0x01;
        assert(!kui_game_port_split_candidate(other, n, crc));
        memcpy(x, original, n);
        assert(!stage(other, x, n, crc));
        assert(!memcmp(x, original, n));
    }
    /* Wrong size or CRC. */
    assert(!kui_game_port_split_candidate(ip, n - 2, crc));
    assert(!kui_game_port_split_candidate(ip, n + 2, crc));
    assert(!kui_game_port_split_candidate(ip, n, crc ^ 1u));
    memcpy(x, original, n);
    assert(!kui_game_port_split_apply(p, x, n, crc ^ 1u));
    assert(!memcmp(x, original, n));
    /* One wrong expected value: each site in turn, nothing written. */
    for (size_t k = 0; k < count; ++k) {
        memcpy(y, original, n);
        put_word(y + e[k].offset, (uint16_t)(e[k].expected ^ 0x0100u));
        memcpy(x, y, n);
        assert(!kui_game_port_split_expected(p, x, n));
        assert(!stage(ip, x, n, crc));
        assert(!memcmp(x, y, n));
        assert(!kui_game_port_split_apply(p, x, n, crc));
        assert(!memcmp(x, y, n));
    }
    free(x);
    free(y);
}

/* Bangai-O (US) is also in the VGA list: its VGA profile and its row on
 * one copy, in both orders, both succeed and give the same bytes. */
static void with_vga(const uint8_t *ip, const uint8_t *original, uint32_t crc, bool real) {
    const struct spec_row *r = &spec[BANGAI_O_US];
    const struct kui_game_vga_profile *port = &kui_game_port_split_profiles[BANGAI_O_US];
    const struct kui_game_vga_profile *vga = kui_game_vga_candidate(ip, r->bytes);
    uint32_t n = r->bytes;
    assert(vga && vga->crc == crc && vga->count && !vga->span_count);
    assert(kui_game_port_split_candidate(ip, n, crc) == port);
    for (size_t a = 0; a < vga->count; ++a)
        for (size_t b = 0; b < port->count; ++b)
            assert(vga->edits[a].offset + 2 <= port->edits[b].offset ||
                port->edits[b].offset + 2 <= vga->edits[a].offset);
    uint8_t *x = malloc(n), *y = malloc(n);
    assert(x && y);
    memcpy(x, original, n);
    assert(kui_game_vga_apply_profile(vga, x, n, crc, NULL, 0));
    assert(kui_game_port_split_apply(port, x, n, crc));
    memcpy(y, original, n);
    assert(kui_game_port_split_apply(port, y, n, crc));
    assert(kui_game_vga_apply_profile(vga, y, n, crc, NULL, 0));
    assert(!memcmp(x, y, n));
    size_t changed = 0;
    for (uint32_t at = 0; at + 1 < n; at += 2) changed += word(x + at) != word(original + at);
    assert(changed == vga->count + port->count);
    printf("%s Bangai-O (US) with its VGA profile: %zu VGA edits and %zu port-split edits apart; "
        "both orders apply and give the same bytes\n", real ? "original" : "synthetic", vga->count, port->count);
    free(x);
    free(y);
}

static void synthetic(void) {
    for (size_t i = 0; i < SPEC_COUNT; ++i) {
        const struct spec_row *r = &spec[i];
        struct kui_game_vga_edit e[MAX_EDITS];
        size_t count = spec_edits(r, e);
        uint8_t ip[256], *x = malloc(r->bytes);
        assert(x);
        for (uint32_t at = 0; at < r->bytes; ++at) x[at] = (uint8_t)(at * 7u + i);
        for (size_t k = 0; k < count; ++k) put_word(x + e[k].offset, e[k].expected);
        make_ip(ip, r);
        /* The synthetic file stands in under the row's CRC; the stage
         * passes the CRC it computed over the loaded file. */
        check_entry(i, ip, x, r->crc, false);
        /* Each row matches only its own IP. */
        for (size_t j = 0; j < SPEC_COUNT; ++j) {
            uint8_t other[256];
            make_ip(other, &spec[j]);
            assert((kui_game_port_split_candidate(other, r->bytes, r->crc) != NULL) == (i == j));
        }
        free(x);
    }
    {
        const struct spec_row *r = &spec[BANGAI_O_US];
        const struct kui_game_vga_profile *port = &kui_game_port_split_profiles[BANGAI_O_US];
        uint8_t ip[256], *x = malloc(r->bytes);
        assert(x);
        make_ip(ip, r);
        const struct kui_game_vga_profile *vga = kui_game_vga_candidate(ip, r->bytes);
        assert(vga);
        for (uint32_t at = 0; at < r->bytes; ++at) x[at] = (uint8_t)(at * 5u + 3u);
        for (size_t k = 0; k < vga->count; ++k) put_word(x + vga->edits[k].offset, vga->edits[k].expected);
        for (size_t k = 0; k < port->count; ++k) put_word(x + port->edits[k].offset, port->edits[k].expected);
        with_vga(ip, x, r->crc, false);
        free(x);
    }
    assert(!kui_game_port_split_candidate(NULL, spec[0].bytes, spec[0].crc));
    assert(!kui_game_port_split_apply(NULL, NULL, 0, 0));
    printf("synthetic: %zu rows matched, applied and refused as specified\n", SPEC_COUNT);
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

static void originals(char **paths, size_t count) {
    uint8_t *exec[SPEC_COUNT], *ip[SPEC_COUNT];
    size_t bytes[SPEC_COUNT];
    uint32_t crc[SPEC_COUNT];
    /* A pair whose program has Fire Pro's size stands alone. */
    size_t only = 0;
    if (count == 1) free(load(paths[0], &only));
    const size_t start = only == spec[FIRE_PRO_JP].bytes ? FIRE_PRO_JP : count <= 2 ? MH2_JP : 0, end = start + count;
    for (size_t i = start; i < end; ++i) {
        size_t ipn;
        exec[i] = load(paths[2 * (i-start)], &bytes[i]);
        ip[i] = load(paths[2 * (i-start) + 1], &ipn);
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
    for (size_t i = start; i < end; ++i) {
        check_entry(i, ip[i], exec[i], crc[i], true);
        /* Each file matches only its own row, under any IP. */
        for (size_t j = start; j < end; ++j)
            assert((kui_game_port_split_candidate(ip[j], (uint32_t)bytes[i], crc[i]) != NULL) == (i == j));
        printf("original %s %s %c: SHA-256 %.16s..., CRC-32 %08x, %zu edits from %06x, "
            "applied and refused as specified\n",
            spec[i].product, spec[i].version, spec[i].area, spec[i].sha, crc[i],
            kui_game_port_split_profiles[i].count, spec[i].first);
    }
    if (!start) with_vga(ip[BANGAI_O_US], exec[BANGAI_O_US], crc[BANGAI_O_US], true);
    for (size_t i = start; i < end; ++i) { free(exec[i]); free(ip[i]); }
}

int main(int argc, char **argv) {
    assert(argc == 1 || argc == 3 || argc == 5 || argc == 1 + 2 * (int)MH2_JP ||
           argc == 1 + 2 * (int)MAGFORCE_US || argc == 1 + 2 * (int)STUNT_GP_EU ||
           argc == 1 + 2 * (int)FIRE_PRO_JP || argc == 1 + 2 * (int)SPEC_COUNT);
    check_catalog();
    check_meaning();
    printf("table and meaning: %zu rows, as section 3\n", SPEC_COUNT);
    synthetic();
    if (argc > 1) originals(argv + 1, (size_t)(argc-1)/2);
    else printf("originals not supplied: synthetic cases only\n");
    printf("game port split: ok\n");
    return 0;
}
