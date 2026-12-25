/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_GAME_PORT_SPLIT_H
#define KUI_GAME_PORT_SPLIT_H
/* docs/cdda-stream-ports-spec.md: games that give every sound channel to
 * one-shot ports leave two stream ports for the CD music reader. A
 * per-game catalog beside the VGA, TV, memory-fit and low-keep catalogs,
 * applied in RAM before the game starts. It uses the VGA catalog's
 * profile and edit structures and its apply rule: every expected
 * halfword is checked before any write, all or nothing. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "kui/game_vga.h"

#include "game_port_split_catalog.inc"

#define KUI_GAME_PORT_SPLIT_COUNT \
    (sizeof(kui_game_port_split_profiles) / sizeof(kui_game_port_split_profiles[0]))

/* Exact identity: IP product, version and area slot, executable size and
 * the unmodified executable's CRC-32 (the TV catalog's test, without its
 * cable and region conditions). */
static inline const struct kui_game_vga_profile *kui_game_port_split_candidate(
        const uint8_t *ip, uint32_t bytes, uint32_t crc) {
    if (!ip) return NULL;
    for (size_t i = 0; i < KUI_GAME_PORT_SPLIT_COUNT; ++i) {
        const struct kui_game_vga_profile *p = &kui_game_port_split_profiles[i];
        if (p->bytes != bytes || p->crc != crc) continue;
        if (!kui_game_vga_field(ip + 0x40, 10, p->product)) continue;
        if (!kui_game_vga_field(ip + 0x4a, 6, p->version)) continue;
        unsigned area = p->area == 'J' ? 0 : p->area == 'U' ? 1 : 2;
        if (ip[0x30 + area] == (uint8_t)p->area) return p;
    }
    return NULL;
}

/* Every expected halfword, read in a copy of the unmodified executable. */
static inline bool kui_game_port_split_expected(const struct kui_game_vga_profile *p,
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
static inline bool kui_game_port_split_apply(const struct kui_game_vga_profile *profile,
        uint8_t *executable, uint32_t bytes, uint32_t original_crc) {
    if (!profile || !profile->crc || profile->sha256 || profile->span_count) return false;
    return kui_game_vga_apply_profile(profile, executable, bytes, original_crc, NULL, 0);
}
#endif
