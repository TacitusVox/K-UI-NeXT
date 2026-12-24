/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_WINCE_CDDA_WWP_SOUND_H
#define KUI_WINCE_CDDA_WWP_SOUND_H
#include "kui/wince_cdda_wwp_kernels.h"

/* The sound DLL builds that World Party's kernel (its nk.exe and coredll.dll)
 * carries. A kernel's record names its build (KUI_WINCE_CDDA_WWP_SOUND in
 * kui/wince_cdda_wwp_kernels.h); World Party's own is the default.
 *
 * The others are builds of the same dsound.dll and sndcore.dll source. Every
 * method the CD music player calls, the stop and voice sweep it waits for and
 * the device and buffer fields it reads are instruction for instruction World
 * Party's, at the places given here: only a helper, two small wrappers and the
 * order of the constant tables differ. Reviews:
 * docs/evidence/world-party-sound-contracts-2026-10-15.md (World Party) and
 * docs/evidence/wince-cdda-wwp-sound-builds-2026-12-24.md (the others).
 * tools/wince_cdda_wwp_kernels.py checks these values against each kernel.
 *
 * Sizes are each PE section's: .text, .pdata and .reloc (the last only in the
 * copies on a disc). CRCs are of 32 bytes without relocations at the RVA. */
#define KUI_WINCE_CDDA_WWP_SOUND_WORLD_PARTY 0
#define KUI_WINCE_CDDA_WWP_SOUND_ARCADE_HITS_2 1
#define KUI_WINCE_CDDA_WWP_SOUND_URBAN_CHAOS 2

#define KUI_WWP_CE_DSOUND_CREATE_CRC 0xa2f5e2c9
#define KUI_WWP_CE_DSOUND_CREATE_BUFFER_CRC 0x34718dd9
#define KUI_WWP_CE_DSOUND_PLAY_CRC 0xeee481b4
#define KUI_WWP_CE_DSOUND_POSITION_CRC 0x4f8e5e6b
#define KUI_WWP_CE_SNDCORE_ENTRY_CRC 0x5ba8b52b
#define KUI_WWP_CE_SNDCORE_RELEASE_CRC 0x53f228af

#if KUI_WINCE_CDDA_WWP_SOUND == KUI_WINCE_CDDA_WWP_SOUND_WORLD_PARTY
#define KUI_WWP_CE_DSOUND_TEXT_BYTES 0x6bd6
#define KUI_WWP_CE_DSOUND_PDATA_BYTES 0x5a8
#define KUI_WWP_CE_DSOUND_RELOC_BYTES 0x806
#define KUI_WWP_CE_DSOUND_SINGLETON_RVA 0x8110
#define KUI_WWP_CE_DSOUND_DEVICE_VTABLE_RVA 0x112c
#define KUI_WWP_CE_DSOUND_BUFFER_VTABLE_RVA 0x1240
#define KUI_WWP_CE_DSOUND_RELEASE_RVA 0x2b7c
#define KUI_WWP_CE_DSOUND_GET_CAPS_RVA 0x2c68
#define KUI_WWP_CE_DSOUND_GET_POSITION_RVA 0x2cb0
#define KUI_WWP_CE_DSOUND_GET_STATUS_RVA 0x2e98
#define KUI_WWP_CE_DSOUND_LOCK_RVA 0x2f28
#define KUI_WWP_CE_DSOUND_PLAY_RVA 0x30c0
#define KUI_WWP_CE_DSOUND_POSITION_RVA 0x338c
#define KUI_WWP_CE_DSOUND_STOP_RVA 0x39e8
#define KUI_WWP_CE_DSOUND_UNLOCK_RVA 0x3afc
#define KUI_WWP_CE_SNDCORE_TEXT_BYTES 0x3db0
#define KUI_WWP_CE_SNDCORE_RELOC_BYTES 0x4be
#define KUI_WWP_CE_SNDCORE_INIT_CRC 0x8303faf9
#define KUI_WWP_CE_SNDCORE_RELEASE_RVA 0x12c4
#elif KUI_WINCE_CDDA_WWP_SOUND == KUI_WINCE_CDDA_WWP_SOUND_ARCADE_HITS_2
/* Midway's Greatest Arcade Hits 2, NFL Quarterback Club 2001 (and Nightmare
 * Creatures II US, Rainbow Six US) */
#define KUI_WWP_CE_DSOUND_TEXT_BYTES 0x6b86
#define KUI_WWP_CE_DSOUND_PDATA_BYTES 0x598
#define KUI_WWP_CE_DSOUND_RELOC_BYTES 0x800
#define KUI_WWP_CE_DSOUND_SINGLETON_RVA 0x810c
#define KUI_WWP_CE_DSOUND_DEVICE_VTABLE_RVA 0x112c
#define KUI_WWP_CE_DSOUND_BUFFER_VTABLE_RVA 0x11dc
#define KUI_WWP_CE_DSOUND_RELEASE_RVA 0x2b60
#define KUI_WWP_CE_DSOUND_GET_CAPS_RVA 0x2c4c
#define KUI_WWP_CE_DSOUND_GET_POSITION_RVA 0x2c94
#define KUI_WWP_CE_DSOUND_GET_STATUS_RVA 0x2e7c
#define KUI_WWP_CE_DSOUND_LOCK_RVA 0x2f0c
#define KUI_WWP_CE_DSOUND_PLAY_RVA 0x30a4
#define KUI_WWP_CE_DSOUND_POSITION_RVA 0x3370
#define KUI_WWP_CE_DSOUND_STOP_RVA 0x39cc
#define KUI_WWP_CE_DSOUND_UNLOCK_RVA 0x3ae0
#define KUI_WWP_CE_SNDCORE_TEXT_BYTES 0x3da0
#define KUI_WWP_CE_SNDCORE_RELOC_BYTES 0x4bc
#define KUI_WWP_CE_SNDCORE_INIT_CRC 0x69fe7f3f
#define KUI_WWP_CE_SNDCORE_RELEASE_RVA 0x12b8
#elif KUI_WINCE_CDDA_WWP_SOUND == KUI_WINCE_CDDA_WWP_SOUND_URBAN_CHAOS
/* Urban Chaos (US), Spirit of Speed 1937 (US) */
#define KUI_WWP_CE_DSOUND_TEXT_BYTES 0x6bd6
#define KUI_WWP_CE_DSOUND_PDATA_BYTES 0x5a8
#define KUI_WWP_CE_DSOUND_RELOC_BYTES 0x806
#define KUI_WWP_CE_DSOUND_SINGLETON_RVA 0x8110
#define KUI_WWP_CE_DSOUND_DEVICE_VTABLE_RVA 0x117c
#define KUI_WWP_CE_DSOUND_BUFFER_VTABLE_RVA 0x1240
#define KUI_WWP_CE_DSOUND_RELEASE_RVA 0x2b7c
#define KUI_WWP_CE_DSOUND_GET_CAPS_RVA 0x2c68
#define KUI_WWP_CE_DSOUND_GET_POSITION_RVA 0x2cb0
#define KUI_WWP_CE_DSOUND_GET_STATUS_RVA 0x2e98
#define KUI_WWP_CE_DSOUND_LOCK_RVA 0x2f28
#define KUI_WWP_CE_DSOUND_PLAY_RVA 0x30c0
#define KUI_WWP_CE_DSOUND_POSITION_RVA 0x338c
#define KUI_WWP_CE_DSOUND_STOP_RVA 0x39e8
#define KUI_WWP_CE_DSOUND_UNLOCK_RVA 0x3afc
#define KUI_WWP_CE_SNDCORE_TEXT_BYTES 0x3da0
#define KUI_WWP_CE_SNDCORE_RELOC_BYTES 0x4bc
#define KUI_WWP_CE_SNDCORE_INIT_CRC 0x69fe7f3f
#define KUI_WWP_CE_SNDCORE_RELEASE_RVA 0x12b8
#else
#error "Unknown World Party kernel sound build"
#endif

/* The same in every build. */
#define KUI_WWP_CE_DSOUND_CREATE_RVA 0x16e8
#define KUI_WWP_CE_DSOUND_CREATE_BUFFER_RVA 0x1ad4
#define KUI_WWP_CE_SNDCORE_PDATA_BYTES 0x3e0
#define KUI_WWP_CE_SNDCORE_ENTRY_RVA 0x10d8
#define KUI_WWP_CE_SNDCORE_INIT_RVA 0x11c8
#endif
