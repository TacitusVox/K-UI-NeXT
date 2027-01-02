/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_ARMADA_CE_PROGRAM_CHANGE_H
#define KUI_ARMADA_CE_PROGRAM_CHANGE_H
/* Changes of one or two instructions in a Windows CE game's own program, made
 * as it comes off the card. Each belongs to a switch of its own, and each
 * place is found by the program's code, whatever the game.
 *
 * The cold stage looks for the code in the disc's own EXE and DLL files and
 * leaves the card block and byte of every place here. The controller makes
 * the change in the block the reader received, after its checksum and before
 * any of it is copied to the game. The card is never written. */
#include <stddef.h>
#include <stdint.h>
#include "kui/armada_ce_stream_seed.h"

/* The 64 bytes before the saved report's seed (armada_ce_stream_report.h):
 * between the source bank and the controller's code, which nothing uses. */
#define KUI_CE_PROGRAM_SEED_ADDRESS (KUI_ARMADA_CE_STREAM_CODE_BEGIN-128u)
#define KUI_CE_PROGRAM_SEED_P2 ((uintptr_t)(KUI_CE_PROGRAM_SEED_ADDRESS|0x20000000u))
#define KUI_CE_PROGRAM_MAGIC0 UINT32_C(0x4350554b) /* KUPC */
#define KUI_CE_PROGRAM_MAGIC1 UINT32_C(0x31304748) /* HG01 */
#define KUI_CE_PROGRAM_PLACES 3u
struct kui_ce_program_seed {
    uint32_t magic[2];
    uint32_t count;             /* places found, 0 to KUI_CE_PROGRAM_PLACES */
    uint32_t files,kib;         /* EXE and DLL files searched */
    struct {uint32_t card_lba;uint16_t at,change;} place[KUI_CE_PROGRAM_PLACES];
    uint32_t found;             /* as count, also when there were too many */
    uint32_t reserved[3],crc32;
};
_Static_assert(sizeof(struct kui_ce_program_seed)==64u && offsetof(struct kui_ce_program_seed,crc32)==60u,
               "program change seed ABI");
_Static_assert(KUI_CE_PROGRAM_SEED_ADDRESS>=KUI_ARMADA_CE_STREAM_SOURCE_BEGIN+KUI_ARMADA_CE_STREAM_SOURCE_BYTES,
               "the seed lies past the source bank");

#define KUI_CE_PROGRAM_CODE_MOST 14u
/* What the stage's lines call them. */
#if KUI_ARMADA_CE_TV60
#define KUI_CE_PROGRAM_NAME "GAME FIX"
#else
#define KUI_CE_PROGRAM_NAME "MOVIE FIX"
#endif
struct kui_ce_program_change {
    uint16_t code[KUI_CE_PROGRAM_CODE_MOST]; /* what it is found by */
    uint8_t halfwords;
    uint8_t first,changed;      /* the halfwords of it that change */
    uint16_t now[2];            /* and what they become */
};
static const struct kui_ce_program_change kui_ce_program_changes[]={
#if KUI_ARMADA_CE_SOFDEC_CLOCK
    /* KUI_CE_SOFDEC_CLOCK (docs/wince-sofdec-clock.md): CRI's Sofdec player
     * takes its time from the movie's sound instead of from a timer. The
     * games' movie layer sets the player's parameter 15, the master clock, to
     * 1 (a timer) for every movie; with 2 the pictures follow the sound. The
     * library changes 2 back to 1 by itself for a movie without sound.
     *
     * mov #15,r5 / mov #1,r6 / jsr @r0 / mov r8,r4 / add #16,r15 /
     * lds.l @r15+,pr / rts / mov.l @r15+,r8 / nop, then the next function's
     * sts.l pr,@-r15 / add #-16,r15: the end of the movie layer's set-up, the
     * same in every copy of the library seen. */
    {{0xe50fu,0xe601u,0x400bu,0x6483u,0x7f10u,0x4f26u,0x000bu,0x68f6u,0x0009u,0x4f22u,0x7ff0u},
     11u,1u,1u,{0xe602u}},
#endif
#if KUI_ARMADA_CE_SCREEN_WAIT
    /* KUI_CE_SCREEN_WAIT (docs/wince-screen-wait.md): the game sleeps while it
     * waits for the screen. Its own loop asks DirectDraw over and over whether
     * the last Flip is done and then calls Flip without a wait, and so leaves
     * no time to the threads below it, such as a movie's picture decoder. With
     * the jump back gone and DDFLIP_WAIT set, Flip itself waits for the same
     * moment, and Windows CE runs the others meanwhile.
     *
     * mov #72,r0 / mov.l @r9,r4 / mov.l @r4,r2 / mov.l @(r0,r2),r2 / jsr @r2 /
     * mov #2,r5 / tst r0,r0 / bf to the first: GetFlipStatus(DDGFS_ISFLIPDONE)
     * until it is done; mov #0,r6 / mov.l @r8,r4 / mov.l @r4,r2 /
     * mov.l @(44,r2),r2 / jsr @r2 / mov #0,r5: Flip(NULL,0). */
    {{0xe048u,0x6492u,0x6242u,0x022eu,0x420bu,0xe502u,0x2008u,0x8bf7u,
      0xe600u,0x6482u,0x6242u,0x522bu,0x420bu,0xe500u},
     14u,7u,2u,{0x0009u,0xe601u}}, /* nop / mov #1,r6 */
#endif
#if KUI_ARMADA_CE_TV60
    /* KUI_CE_TV60 (docs/wince-pal-60hz.md): three European games ask
     * DirectDraw for a 50 Hz television picture only, which a console set to
     * NTSC does not have. SetDisplayMode(640,480,16,25,flags) becomes
     * (640,480,16,0,0), the console's own picture, as the US discs ask for.
     *
     * Super Runabout: mov.l r3,@(16,r15) / mov #64,r2 become mov #0,r2 /
     * mov.l r2,@(16,r15); the shift and store after them then give 0 too. */
    {{0x60a2u,0x8832u,0x8b01u,0xe119u,0x2a12u,0x6492u,0xe319u,0x1f34u,0xe240u,0x959fu,0x4218u,0x1f25u,0xe054u,0x6342u},
     14u,7u,2u,{0xe200u,0x1f24u}},
    /* KISS Psycho Circus, one code for two places: mov #64,r1 and mov #25,r2
     * become mov #0. Its own question for 50 or 60 Hz comes after. */
    {{0x2998u,0x8912u,0x51f7u,0xe054u,0x6512u,0xe140u,0x52f6u,0x4118u,0x6622u,0xe219u,0xd31du,0x6482u,0x6732u,0x1f24u},
     14u,5u,1u,{0xe100u}},
    {{0x2998u,0x8912u,0x51f7u,0xe054u,0x6512u,0xe140u,0x52f6u,0x4118u,0x6622u,0xe219u,0xd31du,0x6482u,0x6732u,0x1f24u},
     14u,9u,1u,{0xe200u}},
    /* The Next Tetris, at its start: mov.l r3,@(16,r15) / mov.l =8000,r2
     * become mov #0,r2 / mov.l r2,@(16,r15). */
    {{0xe319u,0x64a2u,0xe054u,0x5582u,0x5683u,0x1f34u,0xd244u,0x1f25u,0x6342u,0x033eu,0x430bu,0xe710u,0x6703u},
     13u,5u,2u,{0xe200u,0x1f24u}},
    /* And where it makes its picture anew: mov.l r2,@(16,r15) /
     * mov.l =8000,r1 become mov #0,r1 / mov.l r1,@(16,r15). */
    {{0x430bu,0x6583u,0xe219u,0x54f8u,0xe054u,0x1f24u,0xd150u,0x1f15u,0x6242u,0x9597u,0x022eu,0x9698u,0x420bu,0xe710u},
     14u,5u,2u,{0xe100u,0x1f14u}},
#endif
};
#define KUI_CE_PROGRAM_CHANGES (sizeof(kui_ce_program_changes)/sizeof(kui_ce_program_changes[0]))
#endif
