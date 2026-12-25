/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_WINCE_CDDA_WORMS_SOUND_H
#define KUI_WINCE_CDDA_WORMS_SOUND_H
#include "kui/wince_cdda_worms_kernels.h"

/* The dsound.dll builds that Worms Armageddon's kernel (its nk.exe, coredll.dll
 * and sndcore.dll) carries. A kernel's record names its build
 * (KUI_WINCE_CDDA_WORMS_SOUND in kui/wince_cdda_worms_kernels.h); Worms
 * Armageddon's own is the default.
 *
 * NFL Quarterback Club 2000's differs in one function, the callback of
 * sndcore's sound thread at 0x1b78. It is 0xc bytes longer, so everything
 * after it lies 0xc later, instruction for instruction the same. The callback
 * was read to its end, not assumed: it also serves the software buffers when
 * the thread wakes without a sound interrupt, and still clears a stopped
 * buffer's active bit only after the last read of its memory. Review:
 * docs/evidence/wince-cdda-worms-sound-build-2026-12-24.md.
 * tools/wince_cdda_worms_kernels.py checks these values against each kernel.
 *
 * Sizes are each PE section's: .text, .pdata and .reloc (the last only in the
 * copies on a disc). CRCs are of 32 bytes without relocations at the RVA. */
#define KUI_WINCE_CDDA_WORMS_SOUND_WORMS_ARMAGEDDON 0
#define KUI_WINCE_CDDA_WORMS_SOUND_QUARTERBACK_CLUB_2000 1

#define KUI_WORMS_CE_DSOUND_PDATA_BYTES 0x610
#define KUI_WORMS_CE_DSOUND_SINGLETON_RVA 0x90a8
#define KUI_WORMS_CE_DSOUND_DEVICE_VTABLE_RVA 0x1154
#define KUI_WORMS_CE_DSOUND_BUFFER_VTABLE_RVA 0x1268
#define KUI_WORMS_CE_DSOUND_CREATE_RVA 0x1598
#define KUI_WORMS_CE_DSOUND_CREATE_CRC 0x3486e9e0
#define KUI_WORMS_CE_DSOUND_CREATE_BUFFER_RVA 0x1924
#define KUI_WORMS_CE_DSOUND_CREATE_BUFFER_CRC 0x06c05de7
#define KUI_WORMS_CE_DSOUND_PLAY_CRC 0x17ca5406
#define KUI_WORMS_CE_DSOUND_POSITION_CRC 0x3f18ba2d
#define KUI_WORMS_CE_SNDCORE_TEXT_BYTES 0x3885
#define KUI_WORMS_CE_SNDCORE_PDATA_BYTES 0x378
#define KUI_WORMS_CE_SNDCORE_RELOC_BYTES 0x494
#define KUI_WORMS_CE_SNDCORE_ENTRY_RVA 0x1110
#define KUI_WORMS_CE_SNDCORE_ENTRY_CRC 0x5e7cdea8
#define KUI_WORMS_CE_SNDCORE_INIT_RVA 0x1200
#define KUI_WORMS_CE_SNDCORE_INIT_CRC 0xa437a283
#define KUI_WORMS_CE_SNDCORE_RELEASE_RVA 0x12f4
#define KUI_WORMS_CE_SNDCORE_RELEASE_CRC 0x05db23f8

#if KUI_WINCE_CDDA_WORMS_SOUND == KUI_WINCE_CDDA_WORMS_SOUND_WORMS_ARMAGEDDON
#define KUI_WORMS_CE_DSOUND_TEXT_BYTES 0x73a6
#define KUI_WORMS_CE_DSOUND_RELOC_BYTES 0x770
#define KUI_WORMS_CE_DSOUND_RELEASE_RVA 0x2744
#define KUI_WORMS_CE_DSOUND_GET_CAPS_RVA 0x283c
#define KUI_WORMS_CE_DSOUND_GET_POSITION_RVA 0x2884
#define KUI_WORMS_CE_DSOUND_GET_STATUS_RVA 0x2980
#define KUI_WORMS_CE_DSOUND_LOCK_RVA 0x2a10
#define KUI_WORMS_CE_DSOUND_PLAY_RVA 0x2bac
#define KUI_WORMS_CE_DSOUND_POSITION_RVA 0x2f00
#define KUI_WORMS_CE_DSOUND_STOP_RVA 0x364c
#define KUI_WORMS_CE_DSOUND_UNLOCK_RVA 0x3744
#elif KUI_WINCE_CDDA_WORMS_SOUND == KUI_WINCE_CDDA_WORMS_SOUND_QUARTERBACK_CLUB_2000
/* NFL Quarterback Club 2000 (US). Its disc has no copy of the DLL, so the
 * .reloc size of one is not known: 0 admits none. */
#define KUI_WORMS_CE_DSOUND_TEXT_BYTES 0x73b6
#define KUI_WORMS_CE_DSOUND_RELOC_BYTES 0x0
#define KUI_WORMS_CE_DSOUND_RELEASE_RVA 0x2750
#define KUI_WORMS_CE_DSOUND_GET_CAPS_RVA 0x2848
#define KUI_WORMS_CE_DSOUND_GET_POSITION_RVA 0x2890
#define KUI_WORMS_CE_DSOUND_GET_STATUS_RVA 0x298c
#define KUI_WORMS_CE_DSOUND_LOCK_RVA 0x2a1c
#define KUI_WORMS_CE_DSOUND_PLAY_RVA 0x2bb8
#define KUI_WORMS_CE_DSOUND_POSITION_RVA 0x2f0c
#define KUI_WORMS_CE_DSOUND_STOP_RVA 0x3658
#define KUI_WORMS_CE_DSOUND_UNLOCK_RVA 0x3750
#else
#error "Unknown dsound.dll build of Worms Armageddon's CD music group"
#endif
#endif
