/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by TacitusVox
 * Helpers shared by the port, card and reader. Internal to SCI2.
 */
#ifndef KUI_SCI2_COMMON_H
#define KUI_SCI2_COMMON_H

#include "sci2.h"
#include <stddef.h>

/* The SCI shifts low bit first. Reversal preserves exactly 0xff. */
static inline uint8_t sci2_reverse(unsigned b) {
    b = ((b & 0x55u) << 1) | ((b >> 1) & 0x55u);
    b = ((b & 0x33u) << 2) | ((b >> 2) & 0x33u);
    return (uint8_t)((b << 4) | (b >> 4));
}

/* Fold one byte with polynomial x^16 + x^12 + x^5 + 1. */
static inline uint16_t sci2_crc16(uint16_t crc, uint8_t byte) {
    unsigned x = (crc >> 8) ^ byte;
    x ^= x >> 4;
    return (uint16_t)((crc << 8) ^ (x << 12) ^ (x << 5) ^ x);
}

/* Defined once in card.c. */
/* Cached and uncached SH-4 aliases of the same RAM compare equal. */
bool sci2_overlaps(const void *a, size_t na, const void *b, size_t nb);
/* The sectors exist and a count*512-byte buffer at p fits the address space. */
bool sci2_in_range(const struct sci2_card *c, uint32_t lba, uint32_t count, const void *p);

#endif
