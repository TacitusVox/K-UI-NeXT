/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_WINCE_CDDA_WORMS_KERNEL_H
#define KUI_WINCE_CDDA_WORMS_KERNEL_H
#include "kui/wince_cdda_worms_kernels.h"
#include <stdint.h>

/* The exact supplied Worms Armageddon US kernel (SHA256 39b80e305947056551318bb6
 * 5529cccc886021be60406c06f3110f7fe03bf571) and its CD music module's kernel
 * contract. Whole-kernel admission must precede use.
 *
 * Another kernel of the group (kui/wince_cdda_worms_kernels.h, selected by
 * KUI_WINCE_CDDA_WORMS_KERNEL) carries this nk.exe build, the older one whose
 * entry function alone differs, or its own reviewed link of the same functions:
 * its NK globals below move by its data block's shift; its ROM header, RAM
 * start and free and the sound DLLs' ROM table entries (zero where the ROM has
 * none) are its own. Only a full-stream CD music module is built for another
 * kernel (Makefile.armada-stream). */
#if KUI_WINCE_CDDA_WORMS_KERNEL != KUI_WINCE_CDDA_WORMS_KERNEL_WORMS_ARMAGEDDON && !KUI_ARMADA_CE_STREAM
#error "Another kernel of Worms Armageddon's group has a full-stream CD music module only"
#endif
#define KUI_WORMS_CE_SHIFT ((uint32_t)(KUI_WINCE_CDDA_WORMS_DATA_SHIFT))
#define KUI_WORMS_CE_ROMHDR ((uint32_t)KUI_WINCE_CDDA_WORMS_ROMHDR)
#define KUI_WORMS_CE_ROMHDR_CRC ((uint32_t)KUI_WINCE_CDDA_WORMS_ROMHDR_CRC)
#define KUI_WORMS_CE_RAM_START ((uint32_t)KUI_WINCE_CDDA_WORMS_RAM_START)
#define KUI_WORMS_CE_RAM_FREE ((uint32_t)KUI_WINCE_CDDA_WORMS_RAM_FREE)

#define KUI_WORMS_CE_CURRENT_PROCESS (UINT32_C(0x8c121890)+KUI_WORMS_CE_SHIFT)
#define KUI_WORMS_CE_PROCESS_BASE (UINT32_C(0x8c1276c0)+KUI_WORMS_CE_SHIFT)
#define KUI_WORMS_CE_MODULE_HEAD (UINT32_C(0x8c121b24)+KUI_WORMS_CE_SHIFT)
#define KUI_WORMS_CE_HEAP_LOW (UINT32_C(0x8c126410)+KUI_WORMS_CE_SHIFT)
#define KUI_WORMS_CE_HEAP_HIGH (UINT32_C(0x8c126414)+KUI_WORMS_CE_SHIFT)
#define KUI_WORMS_CE_APISETS (UINT32_C(0x8c128a60)+KUI_WORMS_CE_SHIFT)
#define KUI_WORMS_CE_IRQ_PENDING (UINT32_C(0x8c121b40)+KUI_WORMS_CE_SHIFT)
#define KUI_WORMS_CE_IRQ_RING (UINT32_C(0x8c121aa8)+KUI_WORMS_CE_SHIFT)
#define KUI_WORMS_CE_IRQ_RESCHEDULE (UINT32_C(0x8c121884)+KUI_WORMS_CE_SHIFT)
#define KUI_WORMS_CE_IRQ_TABLE (UINT32_C(0x8c121c04)+KUI_WORMS_CE_SHIFT)
#define KUI_WORMS_CE_COREDLL_TOC ((uint32_t)KUI_WINCE_CDDA_WORMS_COREDLL_TOC)
#define KUI_WORMS_CE_SNDCORE_TOC ((uint32_t)KUI_WINCE_CDDA_WORMS_SNDCORE_TOC)
#define KUI_WORMS_CE_DSOUND_TOC ((uint32_t)KUI_WINCE_CDDA_WORMS_DSOUND_TOC)
#ifdef KUI_WINCE_CDDA_WORMS_MAPLEDEV_TOC
#define KUI_WORMS_CE_MAPLEDEV_TOC ((uint32_t)KUI_WINCE_CDDA_WORMS_MAPLEDEV_TOC)
#if KUI_ARMADA_CE_STREAM && !KUI_ARMADA_CE_STREAM_MANATEE
#error "This kernel has no DirectSound: build its CD music with KUI_CE_CDDA_OUTPUT=manatee"
#endif
#elif KUI_ARMADA_CE_STREAM_MANATEE
#error "KUI_CE_CDDA_OUTPUT=manatee is for a kernel without DirectSound"
#endif

_Static_assert(KUI_WORMS_CE_IRQ_TABLE==KUI_WORMS_CE_IRQ_PENDING+0xc4u,
    "reviewed Worms Armageddon interrupt table geometry");
#endif
