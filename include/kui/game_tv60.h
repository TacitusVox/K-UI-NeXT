/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_GAME_TV60_H
#define KUI_GAME_TV60_H
/* docs/pal-60hz-tv-catalog.md: PAL games at 60 Hz on a TV cable. A per-game
 * catalog beside the VGA catalog, applied in RAM before the game starts,
 * only on a TV cable on an NTSC console. It uses the VGA catalog's profile
 * and edit structures and its apply rule: every expected halfword is
 * checked before any write, all or nothing. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "kui/game_vga.h"

#include "game_tv60_catalog.inc"

#define KUI_GAME_TV60_COUNT (sizeof(kui_game_tv60_profiles) / sizeof(kui_game_tv60_profiles[0]))
/* The flash's factory partition (partition 0), uncached. KOS finds it via
 * the BIOS; the stage reads its fixed address. Only the two NTSC codes
 * count, so a wrong address can only leave a game unchanged. */
#define KUI_GAME_TV60_REGION_ADDRESS UINT32_C(0xa021a000)
#define KUI_GAME_TV60_REGION_BYTES 5u

enum kui_game_tv60_outcome {
    KUI_GAME_TV60_NONE = 0,      /* no entry, or not a TV cable: no line */
    KUI_GAME_TV60_APPLY = 1,     /* entry, TV cable, NTSC console */
    KUI_GAME_TV60_NOT_NTSC = 2,  /* entry, TV cable, console not JP/US */
};

/* PA8/PA9 configured as inputs (PCTRA bits 16 and 18 clear), as the VGA
 * check requires, and the cable code 2 (RGB) or 3 (composite/S-video). */
static inline bool kui_game_tv60_cable_is_tv(uint32_t pctra, uint16_t pdtra) {
    if (pctra & UINT32_C(0x00050000)) return false;
    unsigned cable = (pdtra >> 8) & 3u;
    return cable == 2u || cable == 3u;
}

/* KOS flashrom_get_region(): "00000" Japan, "00110" US, "00211" Europe. */
static inline bool kui_game_tv60_region_ntsc(const uint8_t region[KUI_GAME_TV60_REGION_BYTES]) {
    static const char japan[] = "00000", us[] = "00110";
    bool jp = true, u = true;
    for (unsigned i = 0; i < KUI_GAME_TV60_REGION_BYTES; ++i) {
        jp = jp && region[i] == (uint8_t)japan[i];
        u = u && region[i] == (uint8_t)us[i];
    }
    return jp || u;
}

/* Exact identity: IP product, version and area slot, executable size and
 * the unmodified executable's CRC-32. */
static inline const struct kui_game_vga_profile *kui_game_tv60_candidate(
        const uint8_t *ip, uint32_t bytes, uint32_t crc) {
    if (!ip) return NULL;
    for (size_t i = 0; i < KUI_GAME_TV60_COUNT; ++i) {
        const struct kui_game_vga_profile *p = &kui_game_tv60_profiles[i];
        if (p->bytes != bytes || p->crc != crc) continue;
        if (!kui_game_vga_field(ip + 0x40, 10, p->product)) continue;
        if (!kui_game_vga_field(ip + 0x4a, 6, p->version)) continue;
        unsigned area = p->area == 'J' ? 0 : p->area == 'U' ? 1 : 2;
        if (ip[0x30 + area] == (uint8_t)p->area) return p;
    }
    return NULL;
}

static inline enum kui_game_tv60_outcome kui_game_tv60_decide(
        const struct kui_game_vga_profile *profile, bool tv_cable,
        const uint8_t region[KUI_GAME_TV60_REGION_BYTES]) {
    if (!profile || !tv_cable) return KUI_GAME_TV60_NONE;
    return kui_game_tv60_region_ntsc(region) ? KUI_GAME_TV60_APPLY : KUI_GAME_TV60_NOT_NTSC;
}

/* The VGA catalog's apply: identity by CRC, then every expected halfword,
 * then the writes. False writes nothing. */
static inline bool kui_game_tv60_apply(const struct kui_game_vga_profile *profile,
        uint8_t *executable, uint32_t bytes, uint32_t original_crc) {
    if (!profile || !profile->crc || profile->sha256 || profile->span_count) return false;
    return kui_game_vga_apply_profile(profile, executable, bytes, original_crc, NULL, 0);
}
#endif
