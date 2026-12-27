/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_GAME_LOW_KEEP_H
#define KUI_GAME_LOW_KEEP_H
/* docs/freestyle-low-keep-spec.md: a game that clears the memory the
 * native readers live in (8C004000-8C007FFF) has that clear skipped. A
 * per-game catalog beside the VGA, TV and memory-fit catalogs, applied in
 * RAM before the game starts. It uses the VGA catalog's profile and edit
 * structures and its apply rule: every expected halfword is checked before
 * any write, all or nothing. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "kui/game_vga.h"

/* docs/cdda-freestyle-study.md: the second edit of Freestyle Scooter's list,
 * the zero byte its V-blank callback writes into the same area. Off until a
 * console run accepts it: every reader that has the list keeps its bytes.
 * Before this default becomes 1, the CD music recipe must pass the value both
 * ways (section 6.7): Makefile.vmu-native-toy-suite passes nothing at 0, so
 * every accepted CD music reader would get the second edit when rebuilt. */
#ifndef KUI_LOW_KEEP_VBLANK
#define KUI_LOW_KEEP_VBLANK 0
#endif
/* The list's entry for Razor Freestyle Scooter (US), the same program. It
 * needs both edits, and it is off so that every accepted reader keeps its
 * bytes. */
#ifndef KUI_LOW_KEEP_RAZOR_US
#define KUI_LOW_KEEP_RAZOR_US 0
#endif
#if KUI_LOW_KEEP_RAZOR_US && !KUI_LOW_KEEP_VBLANK
#error "KUI_LOW_KEEP_RAZOR_US needs KUI_LOW_KEEP_VBLANK"
#endif
#include "game_low_keep_catalog.inc"

#define KUI_GAME_LOW_KEEP_COUNT \
    (sizeof(kui_game_low_keep_profiles) / sizeof(kui_game_low_keep_profiles[0]))

/* Exact identity: IP product, version and area slot, executable size and
 * the unmodified executable's CRC-32 (the TV catalog's test, without its
 * cable and region conditions). */
static inline const struct kui_game_vga_profile *kui_game_low_keep_candidate(
        const uint8_t *ip, uint32_t bytes, uint32_t crc) {
    if (!ip) return NULL;
    for (size_t i = 0; i < KUI_GAME_LOW_KEEP_COUNT; ++i) {
        const struct kui_game_vga_profile *p = &kui_game_low_keep_profiles[i];
        if (p->bytes != bytes || p->crc != crc) continue;
        if (!kui_game_vga_field(ip + 0x40, 10, p->product)) continue;
        if (!kui_game_vga_field(ip + 0x4a, 6, p->version)) continue;
        unsigned area = p->area == 'J' ? 0 : p->area == 'U' ? 1 : 2;
        if (ip[0x30 + area] == (uint8_t)p->area) return p;
    }
    return NULL;
}

/* Every expected halfword, read in a copy of the unmodified executable. */
static inline bool kui_game_low_keep_expected(const struct kui_game_vga_profile *p,
        const uint8_t *executable, uint32_t bytes) {
    if (!p || !executable || !p->count || p->bytes != bytes) return false;
    for (size_t i = 0; i < p->count; ++i) {
        const struct kui_game_vga_edit *e = &p->edits[i];
        if ((e->offset & 1u) || e->offset > bytes - 2u) return false;
        uint16_t v = (uint16_t)(executable[e->offset] | executable[e->offset + 1] << 8);
        if (v != e->expected) return false;
    }
    return true;
}

/* The VGA catalog's apply: identity by CRC, then every expected halfword,
 * then the writes. False writes nothing. */
static inline bool kui_game_low_keep_apply(const struct kui_game_vga_profile *profile,
        uint8_t *executable, uint32_t bytes, uint32_t original_crc) {
    if (!profile || !profile->crc || profile->sha256 || profile->span_count) return false;
    return kui_game_vga_apply_profile(profile, executable, bytes, original_crc, NULL, 0);
}
#endif
