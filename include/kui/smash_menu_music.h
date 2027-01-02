/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_SMASH_MENU_MUSIC_H
#define KUI_SMASH_MENU_MUSIC_H
#include <stdint.h>
/* The music of Smash Pack's own menu (docs/smash-menu-music-spec.md): one
 * audio track, played over and over while the menu runs. The player lies in
 * the last 16 KiB of memory, which the menu's heap is asked to leave. */
#define KUI_SMASH_MENU_MUSIC_TRACK 39u
#define KUI_SMASH_MENU_MUSIC_P1 UINT32_C(0x8cffc000)
#define KUI_SMASH_MENU_MUSIC_BYTES 0x4000u
#define KUI_SMASH_MENU_MUSIC_RUNS 8u
#define KUI_SMASH_MENU_MUSIC_MAGIC UINT32_C(0x4353554d)   /* MUSC */
/* The raw card read at KUI_SMASH_MENU_LOADER_RAW_P2, as the music asks for
 * it: a block lost to the menu's own bus traffic is an answer, not a fault
 * that the resident keeps; and, after one, without the DMA channel. */
#define KUI_SMASH_MENU_MUSIC_SOFT UINT32_C(0x80000000)
#define KUI_SMASH_MENU_MUSIC_PROGRAMMED UINT32_C(0x40000000)
/* With a count and a place that a read could have: whether the reader is done
 * with the card. Nothing is read (docs/smash-genesis-start-spec.md). */
#define KUI_SMASH_MENU_PROBE UINT32_C(0x20000000)
/* The menu's functions that the player stands before. */
#define KUI_SMASH_MENU_VBLANK UINT32_C(0x8c010120)
#define KUI_SMASH_MENU_PLAY UINT32_C(0x8c03afdc)
#define KUI_SMASH_MENU_STOP UINT32_C(0x8c03b00c)
#define KUI_SMASH_MENU_UNHOOK UINT32_C(0x8c03bab0)
/* The start of the player's image. The stage fills in the track's pieces on
 * the card, in the track's order, and their sum in 512-byte blocks. */
struct kui_smash_menu_music {
    uint32_t magic,bytes;
    uint32_t vblank,play,stop,unhook;
    uint32_t blocks,runs;
    struct {uint32_t lba,blocks;} run[KUI_SMASH_MENU_MUSIC_RUNS];
};
#endif
