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
 * order of the constant tables differ. Two builds have more, read to its end:
 * the volume routine that Play ends in has one more case, for a buffer with a
 * 3D interface, which the player's never has (Bang! Gunship Elite's and KISS
 * Psycho Circus's), and one wait is gone from Play (KISS's). Reviews:
 * docs/evidence/world-party-sound-contracts-2026-10-15.md (World Party) and
 * docs/evidence/wince-cdda-wwp-sound-builds-2026-12-24.md (the others).
 * tools/wince_cdda_wwp_kernels.py checks these values against each kernel.
 *
 * Sizes are each PE section's: .text, .pdata and .reloc (the last only in the
 * copies on a disc). CRCs are of 32 bytes without relocations at the RVA. */
#define KUI_WINCE_CDDA_WWP_SOUND_WORLD_PARTY 0
#define KUI_WINCE_CDDA_WWP_SOUND_ARCADE_HITS_2 1
#define KUI_WINCE_CDDA_WWP_SOUND_URBAN_CHAOS 2
#define KUI_WINCE_CDDA_WWP_SOUND_NET_DE_PARA 3
#define KUI_WINCE_CDDA_WWP_SOUND_GUNSHIP_ELITE 4
#define KUI_WINCE_CDDA_WWP_SOUND_SNO_CROSS 5
#define KUI_WINCE_CDDA_WWP_SOUND_KISS_PSYCHO_CIRCUS 6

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
/* Midway's Greatest Arcade Hits 2, NFL Quarterback Club 2001 (US), Hello
 * Kitty no Waku Waku Cookies (Japan), Tom Clancy's Rainbow Six (US) (and
 * Nightmare Creatures II US) */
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
#elif KUI_WINCE_CDDA_WWP_SOUND == KUI_WINCE_CDDA_WWP_SOUND_NET_DE_PARA
/* Net de Para (Japan): World Party's dsound.dll with Greatest Arcade Hits 2's
 * sndcore.dll */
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
#define KUI_WWP_CE_SNDCORE_TEXT_BYTES 0x3da0
#define KUI_WWP_CE_SNDCORE_RELOC_BYTES 0x4bc
#define KUI_WWP_CE_SNDCORE_INIT_CRC 0x69fe7f3f
#define KUI_WWP_CE_SNDCORE_RELEASE_RVA 0x12b8
#elif KUI_WINCE_CDDA_WWP_SOUND == KUI_WINCE_CDDA_WWP_SOUND_GUNSHIP_ELITE
/* Bang! Gunship Elite (US), Miss Moonlight (Japan): World Party's dsound.dll
 * with a longer SetVolume */
#define KUI_WWP_CE_DSOUND_TEXT_BYTES 0x6bf6
#define KUI_WWP_CE_DSOUND_PDATA_BYTES 0x5a8
#define KUI_WWP_CE_DSOUND_RELOC_BYTES 0x806
#define KUI_WWP_CE_DSOUND_SINGLETON_RVA 0x8110
#define KUI_WWP_CE_DSOUND_DEVICE_VTABLE_RVA 0x1194
#define KUI_WWP_CE_DSOUND_BUFFER_VTABLE_RVA 0x11dc
#define KUI_WWP_CE_DSOUND_RELEASE_RVA 0x2b7c
#define KUI_WWP_CE_DSOUND_GET_CAPS_RVA 0x2c68
#define KUI_WWP_CE_DSOUND_GET_POSITION_RVA 0x2cb0
#define KUI_WWP_CE_DSOUND_GET_STATUS_RVA 0x2e98
#define KUI_WWP_CE_DSOUND_LOCK_RVA 0x2f28
#define KUI_WWP_CE_DSOUND_PLAY_RVA 0x30c0
#define KUI_WWP_CE_DSOUND_POSITION_RVA 0x338c
#define KUI_WWP_CE_DSOUND_STOP_RVA 0x3a00
#define KUI_WWP_CE_DSOUND_UNLOCK_RVA 0x3b14
#define KUI_WWP_CE_SNDCORE_TEXT_BYTES 0x3db0
#define KUI_WWP_CE_SNDCORE_RELOC_BYTES 0x4be
#define KUI_WWP_CE_SNDCORE_INIT_CRC 0x8303faf9
#define KUI_WWP_CE_SNDCORE_RELEASE_RVA 0x12c4
#elif KUI_WINCE_CDDA_WWP_SOUND == KUI_WINCE_CDDA_WWP_SOUND_SNO_CROSS
/* Sno-Cross Championship Racing (US): World Party's dsound.dll with its method
 * tables in another order */
#define KUI_WWP_CE_DSOUND_TEXT_BYTES 0x6bd6
#define KUI_WWP_CE_DSOUND_PDATA_BYTES 0x5a8
#define KUI_WWP_CE_DSOUND_RELOC_BYTES 0x806
#define KUI_WWP_CE_DSOUND_SINGLETON_RVA 0x8110
#define KUI_WWP_CE_DSOUND_DEVICE_VTABLE_RVA 0x1194
#define KUI_WWP_CE_DSOUND_BUFFER_VTABLE_RVA 0x11dc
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
#elif KUI_WINCE_CDDA_WWP_SOUND == KUI_WINCE_CDDA_WWP_SOUND_KISS_PSYCHO_CIRCUS
/* KISS Psycho Circus: The Nightmare Child (US): Bang! Gunship Elite's
 * dsound.dll, but Play returns without waiting for the sound processor to start
 * the voice, as Worms Armageddon's Play always does. The disc has no copy of
 * the sound DLLs, so the .reloc size of one is not known: 0 admits none. */
#define KUI_WWP_CE_DSOUND_TEXT_BYTES 0x6bc6
#define KUI_WWP_CE_DSOUND_PDATA_BYTES 0x5a8
#define KUI_WWP_CE_DSOUND_RELOC_BYTES 0x0
#define KUI_WWP_CE_DSOUND_SINGLETON_RVA 0x810c
#define KUI_WWP_CE_DSOUND_DEVICE_VTABLE_RVA 0x1194
#define KUI_WWP_CE_DSOUND_BUFFER_VTABLE_RVA 0x11dc
#define KUI_WWP_CE_DSOUND_RELEASE_RVA 0x2b7c
#define KUI_WWP_CE_DSOUND_GET_CAPS_RVA 0x2c68
#define KUI_WWP_CE_DSOUND_GET_POSITION_RVA 0x2cb0
#define KUI_WWP_CE_DSOUND_GET_STATUS_RVA 0x2e98
#define KUI_WWP_CE_DSOUND_LOCK_RVA 0x2f28
#define KUI_WWP_CE_DSOUND_PLAY_RVA 0x30c0
#define KUI_WWP_CE_DSOUND_POSITION_RVA 0x3380
#define KUI_WWP_CE_DSOUND_STOP_RVA 0x39f4
#define KUI_WWP_CE_DSOUND_UNLOCK_RVA 0x3b08
#define KUI_WWP_CE_SNDCORE_TEXT_BYTES 0x3da0
#define KUI_WWP_CE_SNDCORE_RELOC_BYTES 0x0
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
