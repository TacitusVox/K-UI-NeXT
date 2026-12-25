/* SPDX-License-Identifier: GPL-3.0-only */
/* docs/cdda-sound-memory-read-spec.md: the CD music reader delivers a game's
 * disc read into sound memory (KUI_NATIVE_GD_SOUND_READ).
 *
 * The low resident's GD service lets the map decide a REQUEST's destination
 * outside main RAM (retail_gd.c guest(), access KUI_RETAIL_MAP_SOUND_VALIDATE
 * plus the alignment), rebases a read's destination without forcing it into
 * main RAM (KUI_NATIVE_GD_SOUND_REBASE) and hands the map each piece's source
 * bytes as its first argument (KUI_NATIVE_GD_SOUND_PIECE). The worker's sound
 * map (src/loader/native_gd_sound.c) admits a read into sound memory clear of
 * the reader's own rings and writes each piece over the G2 bus by the CD music
 * output's rules; every other address goes to the resident's map unchanged.
 * The stage publishes the sound map in the service's map pointer once
 * (descriptor KSM1 at the worker's trace table +84). */
#ifndef KUI_NATIVE_GD_SOUND_H
#define KUI_NATIVE_GD_SOUND_H
#include <stdint.h>

/* Access codes the resident passes for a destination outside main RAM, from
 * a VALIDATE caller only: 0x40 + the caller's alignment (0x60 a DMA read's
 * destination, 0x42 a PIO read's, 0x41 GETSCD's). The map's other codes are
 * 0 to 4. */
#define KUI_RETAIL_MAP_SOUND_VALIDATE 0x40u
#define KUI_NATIVE_GD_SOUND_DMA (KUI_RETAIL_MAP_SOUND_VALIDATE + 32u)
#define KUI_NATIVE_GD_SOUND_PIO (KUI_RETAIL_MAP_SOUND_VALIDATE + 2u)
#define KUI_NATIVE_GD_SOUND_GETSCD (KUI_RETAIL_MAP_SOUND_VALIDATE + 1u)

/* 4.1 (b): a read's destination keeps its physical address (P1), in place of
 * (d & 0x00ffffff) | 0x8c000000. Equal to it for every 0C/8C/AC main-RAM
 * destination guest() admits. */
#define KUI_NATIVE_GD_SOUND_REBASE(destination) \
    (((destination) & UINT32_C(0x1fffffff)) | UINT32_C(0x80000000))
/* 4.1 (c): write_out's map call passes the piece's source in place of the
 * service's context (which the resident's map ignores). */
#define KUI_NATIVE_GD_SOUND_PIECE(source, context) ((void *)(uintptr_t)(source))

/* Sound memory: physical 00800000..009FFFFF, in area 00, 80 or A0. */
#define KUI_NATIVE_GD_SOUND_BEGIN UINT32_C(0x00800000)
#define KUI_NATIVE_GD_SOUND_END UINT32_C(0x00a00000)
/* 3.3: the reader's own places in sound memory (TOY_CDDA_SPARE with
 * AUDIO64), refused whatever the driver: AUDIO64's ring with its guard lines,
 * and MANATEE 1, MANATEE 1 before 1.01.37 and NAMIHEI's (MANATEE 2's lies
 * inside it). Offsets in sound memory, end exclusive. */
#define KUI_NATIVE_GD_SOUND_REFUSED_A_BEGIN UINT32_C(0xd040)
#define KUI_NATIVE_GD_SOUND_REFUSED_A_END UINT32_C(0x10000)
#define KUI_NATIVE_GD_SOUND_REFUSED_B_BEGIN UINT32_C(0x15000)
#define KUI_NATIVE_GD_SOUND_REFUSED_B_END UINT32_C(0x18000)
/* The largest piece write_out hands the map: one sector of user data. */
#define KUI_NATIVE_GD_SOUND_PIECE_MAX 2048u

/* 3.2: the CD music output's bus rules (src/loader/toy_cdda_output.c). */
#define KUI_NATIVE_GD_SOUND_FIFO UINT32_C(0xa05f688c)
#define KUI_NATIVE_GD_SOUND_FIFO_MASK 0x31u
#define KUI_NATIVE_GD_SOUND_G2_DMA UINT32_C(0xa05f7800)
#define KUI_NATIVE_GD_SOUND_POLL_LIMIT 40000u
#define KUI_NATIVE_GD_SOUND_BURST 8u

/* 4.2: a stop's marker ("SM") and reasons. */
#define KUI_NATIVE_GD_SOUND_STOP UINT32_C(0x534d0000)
#define KUI_NATIVE_GD_SOUND_RECHECK 1u
#define KUI_NATIVE_GD_SOUND_DMA_BUSY 2u
#define KUI_NATIVE_GD_SOUND_FIFO_BUSY 3u

/* 4.3: the worker's descriptor behind the heap restart handler's, at the
 * trace table +84: "KSM1", version 1, the sound map's entry. */
#define KUI_NATIVE_GD_SOUND_MAGIC UINT32_C(0x314d534b)
#define KUI_NATIVE_GD_SOUND_TABLE_OFFSET 84u
#define KUI_NATIVE_GD_SOUND_DESCRIPTOR_BYTES 12u
/* The live region's shared.service.ops.map. */
#define KUI_NATIVE_GD_SOUND_MAP_OFFSET UINT32_C(0x324)

uint8_t *kui_native_gd_sound_map(void *context, uint32_t address, uint32_t bytes, int access);
#endif
