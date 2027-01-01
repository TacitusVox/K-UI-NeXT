/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_ARMADA_CE_SOFDEC_CLOCK_H
#define KUI_ARMADA_CE_SOFDEC_CLOCK_H
/* KUI_CE_SOFDEC_CLOCK (docs/wince-sofdec-clock.md): CRI's Sofdec player takes
 * its time from the movie's sound instead of from a timer of its own.
 *
 * The games' movie layer sets the player's parameter 15, the master clock, to
 * 1 (a timer) for every movie. That timer goes on while late data holds the
 * sound back; the player then finds every picture overdue and leaves it out,
 * and when it is more than a few seconds behind it shows none again while the
 * sound plays on. With 2 the pictures follow the sound. The library changes 2
 * back to 1 by itself for a movie without sound.
 *
 * The cold stage looks for that one call, by its code, in the disc's own EXE
 * and DLL files, whatever the game, and leaves the card block and byte of its
 * operand here. The controller changes that byte in the block the reader
 * received, after its checksum and before any of it is copied to the game.
 * The card is never written. */
#include <stddef.h>
#include <stdint.h>
#include "kui/armada_ce_stream_seed.h"

/* The 64 bytes before the saved report's seed (armada_ce_stream_report.h):
 * between the source bank and the controller's code, which nothing uses. */
#define KUI_CE_SOFDEC_SEED_ADDRESS (KUI_ARMADA_CE_STREAM_CODE_BEGIN-128u)
#define KUI_CE_SOFDEC_SEED_P2 ((uintptr_t)(KUI_CE_SOFDEC_SEED_ADDRESS|0x20000000u))
#define KUI_CE_SOFDEC_MAGIC0 UINT32_C(0x5346554b) /* KUFS */
#define KUI_CE_SOFDEC_MAGIC1 UINT32_C(0x31304b43) /* CK01 */
#define KUI_CE_SOFDEC_HITS 3u
struct kui_ce_sofdec_seed {
    uint32_t magic[2];
    uint32_t count;             /* places found, 0 to KUI_CE_SOFDEC_HITS */
    uint32_t files,kib;         /* EXE and DLL files searched */
    struct {uint32_t card_lba,at;} hit[KUI_CE_SOFDEC_HITS];
    uint32_t found;             /* as count, also when there were too many */
    uint32_t reserved[3],crc32;
};
_Static_assert(sizeof(struct kui_ce_sofdec_seed)==64u && offsetof(struct kui_ce_sofdec_seed,crc32)==60u,
               "sofdec seed ABI");
_Static_assert(KUI_CE_SOFDEC_SEED_ADDRESS>=KUI_ARMADA_CE_STREAM_SOURCE_BEGIN+KUI_ARMADA_CE_STREAM_SOURCE_BYTES,
               "the seed lies past the source bank");

/* mov #15,r5 / mov #1,r6 / jsr @r0 / mov r8,r4 / add #16,r15 / lds.l @r15+,pr
 * / rts / mov.l @r15+,r8 / nop, then the next function's sts.l pr,@-r15 /
 * add #-16,r15: the end of the movie layer's set-up, the same in every copy
 * of the library seen. */
#define KUI_CE_SOFDEC_CODE {0xe50fu,0xe601u,0x400bu,0x6483u,0x7f10u,0x4f26u, \
    0x000bu,0x68f6u,0x0009u,0x4f22u,0x7ff0u}
#define KUI_CE_SOFDEC_CODE_HALFWORDS 11u
#define KUI_CE_SOFDEC_OPERAND 2u   /* the byte 01 of mov #1,r6 */
#define KUI_CE_SOFDEC_TIMER 1u
#define KUI_CE_SOFDEC_SOUND 2u
#endif
