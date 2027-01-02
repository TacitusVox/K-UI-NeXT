/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_RETAIL_WAVE_DMA_H
#define KUI_RETAIL_WAVE_DMA_H
#include <stdint.h>

/* Retail Dreamcast AICA wave memory: 2 MiB at physical 00800000. Admit a
 * DMA destination whose whole span lies inside it, by its physical, P1 or
 * P2 address (the alias rule of retail_vram_dma.h), with address and length
 * multiples of 32. Return the uncached P2 address, or 0. This pure helper
 * performs no access and no cache operation. The other areas below main RAM
 * (firmware, flash, registers, the AICA's registers, the expansion bus and
 * the mirrors above 009FFFFF) stay refused.
 * docs/pack-sound-memory-dma-spec.md */
static inline __attribute__((always_inline)) uint32_t kui_retail_wave_dma_map(
    uint32_t address, uint32_t bytes) {
    uint32_t segment = address >> 29;
    if(segment && (segment & ~1u) != 4u) return 0u;
    if((address & UINT32_C(0x1fe00000)) != UINT32_C(0x00800000)) return 0u;
    if(!bytes || ((address | bytes) & 31u) ||
       bytes - 1u > UINT32_C(0x001fffff) - (address & UINT32_C(0x001fffff))) return 0u;
    return (address & UINT32_C(0x1fffffff)) | UINT32_C(0xa0000000);
}
#endif
