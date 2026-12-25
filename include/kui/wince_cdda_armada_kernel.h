/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_WINCE_CDDA_ARMADA_KERNEL_H
#define KUI_WINCE_CDDA_ARMADA_KERNEL_H
#include "kui/wince_cdda_armada_kernels.h"
#include <stdint.h>

/* The exact supplied Star Trek: Armada US kernel (SHA256 a7628c78090fce2c93012d5e4db61420
 * 96e138dceb7ebbf555142e902ca03c1f) and its CD music module's kernel contract.
 * Whole-kernel admission must precede use.
 *
 * Another kernel of Armada's group (kui/wince_cdda_armada_kernels.h, selected
 * by KUI_WINCE_CDDA_ARMADA_KERNEL) carries this nk.exe build: its NK globals
 * below move by its data block's shift; its ROM header, RAM start and free and
 * the sound DLLs' ROM table entries are its own. Armada's own record has shift
 * 0 and exactly the reviewed values. Only a full-stream CD music module is
 * built for another kernel (Makefile.armada-stream). */
#if KUI_WINCE_CDDA_ARMADA_KERNEL != KUI_WINCE_CDDA_ARMADA_KERNEL_ARMADA && !KUI_ARMADA_CE_STREAM
#error "Another kernel of Armada's group has a full-stream CD music module only"
#endif
#define KUI_ARMADA_CE_SHIFT ((uint32_t)(KUI_WINCE_CDDA_ARMADA_DATA_SHIFT))
#define KUI_ARMADA_CE_ROMHDR ((uint32_t)KUI_WINCE_CDDA_ARMADA_ROMHDR)
#define KUI_ARMADA_CE_ROMHDR_CRC ((uint32_t)KUI_WINCE_CDDA_ARMADA_ROMHDR_CRC)
#define KUI_ARMADA_CE_RAM_START ((uint32_t)KUI_WINCE_CDDA_ARMADA_RAM_START)
#define KUI_ARMADA_CE_RAM_FREE ((uint32_t)KUI_WINCE_CDDA_ARMADA_RAM_FREE)

#define KUI_ARMADA_CE_CURRENT_PROCESS (UINT32_C(0x8c145890)+KUI_ARMADA_CE_SHIFT)
#define KUI_ARMADA_CE_PROCESS_BASE (UINT32_C(0x8c14e6e0)+KUI_ARMADA_CE_SHIFT)
#define KUI_ARMADA_CE_MODULE_HEAD (UINT32_C(0x8c145b24)+KUI_ARMADA_CE_SHIFT)
#define KUI_ARMADA_CE_HEAP_LOW (UINT32_C(0x8c14d430)+KUI_ARMADA_CE_SHIFT)
#define KUI_ARMADA_CE_HEAP_HIGH (UINT32_C(0x8c14d434)+KUI_ARMADA_CE_SHIFT)
#define KUI_ARMADA_CE_APISETS (UINT32_C(0x8c14fa80)+KUI_ARMADA_CE_SHIFT)
#define KUI_ARMADA_CE_IRQ_PENDING (UINT32_C(0x8c145b40)+KUI_ARMADA_CE_SHIFT)
#define KUI_ARMADA_CE_IRQ_RING (UINT32_C(0x8c145aa8)+KUI_ARMADA_CE_SHIFT)
#define KUI_ARMADA_CE_IRQ_RESCHEDULE (UINT32_C(0x8c145884)+KUI_ARMADA_CE_SHIFT)
#define KUI_ARMADA_CE_IRQ_TABLE (UINT32_C(0x8c145c04)+KUI_ARMADA_CE_SHIFT)
#define KUI_ARMADA_CE_COREDLL_TOC ((uint32_t)KUI_WINCE_CDDA_ARMADA_COREDLL_TOC)
#define KUI_ARMADA_CE_SNDCORE_TOC ((uint32_t)KUI_WINCE_CDDA_ARMADA_SNDCORE_TOC)
#define KUI_ARMADA_CE_DSOUND_TOC ((uint32_t)KUI_WINCE_CDDA_ARMADA_DSOUND_TOC)

_Static_assert(KUI_ARMADA_CE_IRQ_TABLE==KUI_ARMADA_CE_IRQ_PENDING+0xc4u,
    "reviewed Armada interrupt table geometry");
#if KUI_WINCE_CDDA_ARMADA_KERNEL == KUI_WINCE_CDDA_ARMADA_KERNEL_ARMADA
_Static_assert(KUI_ARMADA_CE_ROMHDR==0x8c141420u && KUI_ARMADA_CE_ROMHDR_CRC==0x7ddd77a1u &&
    KUI_ARMADA_CE_RAM_START==0x8c142000u && KUI_ARMADA_CE_RAM_FREE==0x8c150000u &&
    KUI_ARMADA_CE_SHIFT==0u && KUI_ARMADA_CE_COREDLL_TOC==0x8c141494u &&
    KUI_ARMADA_CE_SNDCORE_TOC==0x8c141694u && KUI_ARMADA_CE_DSOUND_TOC==0x8c1416b4u &&
    KUI_WINCE_CDDA_ARMADA_KERNEL_BYTES==1253376 && KUI_WINCE_CDDA_ARMADA_PREFIX_CRC==0x6200729cu &&
    KUI_WINCE_CDDA_ARMADA_BODY_CRC==0xb9f755bcu,
    "Armada's record is its reviewed kernel contract");
#endif
#endif
