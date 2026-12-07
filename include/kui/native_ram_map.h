/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_RAM_MAP_H
#define KUI_NATIVE_RAM_MAP_H
#include "kui/retail_loader_layout.h"
#include <stdint.h>

/* Console RAM-map test for games without an SDK heap lease. Just before the
 * game starts, the standalone stage writes an address-derived word to every
 * 128 KiB page above the loaded executable that its own image, BSS and stack
 * do not occupy. At menu return the resident reports, per page, whether every
 * word still holds that value. Any write by the game, its DMA or the reader
 * clears the page's bit for the rest of the session. A set bit is evidence
 * that one session never wrote the page; it reserves nothing. */
#define KUI_NATIVE_RAM_MAP_BEGIN UINT32_C(0x8c000000)
#define KUI_NATIVE_RAM_MAP_PAGE_SHIFT 17
#define KUI_NATIVE_RAM_MAP_PAGE_BYTES (UINT32_C(1)<<KUI_NATIVE_RAM_MAP_PAGE_SHIFT)
/* One bit per page, 32 pages (4 MiB) per word: four words, one screen row. */
#define KUI_NATIVE_RAM_MAP_WORDS \
    ((KUI_RETAIL_RAM_END-KUI_NATIVE_RAM_MAP_BEGIN)>>(KUI_NATIVE_RAM_MAP_PAGE_SHIFT+5))
#define KUI_NATIVE_RAM_MAP_KEY UINT32_C(0x4b55494e)
/* Optional second row, LOW: 128 pages of 8 KiB over 1 MiB at the bottom of
 * a large SDK pool (Speed Devils: docs/cdda-speed-devils-ram-map.md). The
 * lowest page a session wrote there holds its deepest allocation's header.
 * With LOW the stage marks from the executable's end rounded to 8 KiB. */
#ifndef KUI_NATIVE_RAM_MAP_LOW
#define KUI_NATIVE_RAM_MAP_LOW 0
#endif
#if KUI_NATIVE_RAM_MAP_LOW != 0 && KUI_NATIVE_RAM_MAP_LOW != 1
#error "KUI_NATIVE_RAM_MAP_LOW must be 0 or 1"
#endif
#define KUI_NATIVE_RAM_MAP_LOW_BEGIN UINT32_C(0x8c370000)
#define KUI_NATIVE_RAM_MAP_LOW_SHIFT 13
#define KUI_NATIVE_RAM_MAP_LOW_PAGE_BYTES (UINT32_C(1)<<KUI_NATIVE_RAM_MAP_LOW_SHIFT)
/* Every row is 128 pages: four words. */
#define KUI_NATIVE_RAM_MAP_ROW_PAGES 128u

static inline uint32_t kui_native_ram_map_word(uint32_t address) {
    return address^KUI_NATIVE_RAM_MAP_KEY;
}
#endif
