/* SPDX-License-Identifier: GPL-3.0-only */
/* Virtua Cop 2's own CD music in Sega Smash Pack (docs/smash-vc2-music-spec.md).
 *
 * The child module carries the player's code in its payload, behind a blank
 * seed. K-UI writes that code and a table of the disc's audio tracks to one
 * file of the card and fills the seed; the stage hands the seed on in the
 * save helper's launch record, and the helper loads the file into the 32 KiB
 * below its own memory before Windows CE starts. */
#ifndef KUI_VC2_MUSIC_H
#define KUI_VC2_MUSIC_H
#define KUI_VC2_MUSIC_P1 0x8cfb8000
#define KUI_VC2_MUSIC_END_P1 0x8cfc0000
#define KUI_VC2_MUSIC_TRACKS 40
#define KUI_VC2_MUSIC_EXTENTS 160
#define KUI_VC2_MUSIC_FILE_BLOCKS 32
#define KUI_VC2_MUSIC_TAPS 23
#ifndef __ASSEMBLER__
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#define KUI_VC2_MUSIC_MAGIC UINT32_C(0x314d5656)       /* VVM1 */
#define KUI_VC2_MUSIC_SEED_MAGIC UINT32_C(0x53565643)  /* CVVS */
#define KUI_VC2_MUSIC_PATH "0:/KUI/apps/games/smash-vc2-music.bin"

/* The audio tracks: where each begins on the disc, its sectors of 2,352
 * bytes, and its card runs. */
struct kui_vc2_music_track {uint32_t fad,sectors,first,count;};
struct kui_vc2_music_extent {uint32_t lba,blocks;};
struct kui_vc2_music_table {
    uint32_t tracks,extents;
    struct kui_vc2_music_track track[KUI_VC2_MUSIC_TRACKS];
    struct kui_vc2_music_extent extent[KUI_VC2_MUSIC_EXTENTS];
};
_Static_assert(sizeof(struct kui_vc2_music_table)==1928u,"VC2 music table");
/* First in the image. finish: called by the way back to the menu, interrupts
 * masked, until it answers that the card and the channels are free; the
 * player starts nothing more. installed: the save helper's
 * hook, once the game's kernel has been changed for the music. */
struct kui_vc2_music_header {
    uint32_t magic,bytes,table,finish,installed,reserved[3];
};
_Static_assert(sizeof(struct kui_vc2_music_header)==32u,"VC2 music header");
#define KUI_VC2_MUSIC_P2 (UINT32_C(KUI_VC2_MUSIC_P1)+UINT32_C(0x20000000))

#define KUI_VC2_MUSIC_INSTALLED (KUI_VC2_MUSIC_P2+offsetof(struct kui_vc2_music_header,installed))

/* In the child module, before the code: blank as built. K-UI fills the file's
 * place; the same record, filled, stands at the start of the launch record's
 * reserved bytes (struct kui_vc2_ce_vmu_persist_config). */
struct kui_vc2_music_seed {
    uint32_t magic,bytes,code_bytes,first_lba,first_blocks,second_lba,head_crc32,file_crc32;
};
_Static_assert(sizeof(struct kui_vc2_music_seed)==32u,"VC2 music seed");
static inline bool kui_vc2_music_seed_blank(const struct kui_vc2_music_seed *s) {
    return s->magic==KUI_VC2_MUSIC_SEED_MAGIC && s->bytes==sizeof(*s) &&
        s->code_bytes>=sizeof(struct kui_vc2_music_header)+sizeof(struct kui_vc2_music_table) &&
        !(s->code_bytes&511u) && s->code_bytes<=512u*KUI_VC2_MUSIC_FILE_BLOCKS &&
        !s->first_lba && !s->first_blocks && !s->second_lba && !s->head_crc32 && !s->file_crc32;
}
static inline bool kui_vc2_music_seed_filled(const struct kui_vc2_music_seed *s) {
    const uint32_t blocks=s->code_bytes/512u;
    return s->magic==KUI_VC2_MUSIC_SEED_MAGIC && s->bytes==sizeof(*s) && !(s->code_bytes&511u) &&
        blocks && blocks<=KUI_VC2_MUSIC_FILE_BLOCKS && s->first_lba && s->first_blocks &&
        s->first_blocks<=blocks && (s->first_blocks==blocks)==(s->second_lba==0u);
}
/* Right behind the header, in the first block: the save helper calls it, by
 * the uncached address and before Windows CE starts, with the card's reader. */
typedef void (*kui_vc2_music_boot_fn)(const struct kui_vc2_music_seed *,uint32_t (*)(uint32_t,uint8_t *));
#endif
#endif
