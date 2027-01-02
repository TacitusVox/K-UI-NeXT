/* SPDX-License-Identifier: GPL-3.0-only */
/* The menu's music (docs/smash-menu-music-spec.md): the player goes into the
 * last 16 KiB of memory and the menu is made to call it. The complete menu
 * was verified by its SHA-256 (smash_menu_loader_prepare) and again behind
 * BOOT2. Without the track's pieces the menu starts as it always did. */
#include "kui/smash_menu_music.h"
extern const uint8_t __smash_menu_music_start[] __asm__("__smash_menu_music_start");
extern const uint8_t __smash_menu_music_stop[] __asm__("__smash_menu_music_stop");
static bool smash_menu_music_runs(struct kui_smash_menu_music *m) {
    if(manifest.track_count<KUI_SMASH_MENU_MUSIC_TRACK)return false;
    const struct kui_retail_track *t=&manifest.slots[KUI_SMASH_MENU_MUSIC_TRACK-1u].track;
    const uint32_t first=kui_retail_track_first_extent(t);
    if(kui_retail_track_control(t) || kui_retail_track_sector_bytes(t)!=KUI_GAME_RAW_BYTES ||
       kui_retail_track_file_offset(t) || !t->extent_count || t->extent_count>KUI_SMASH_MENU_MUSIC_RUNS)return false;
    /* A last block the track only begins is left out. */
    uint32_t left=(t->end_lba-t->start_lba)*(KUI_GAME_RAW_BYTES/16u)/32u;
    m->blocks=left;
    for(unsigned i=0;i<t->extent_count;i++) {
        const struct kui_retail_extent *e=&manifest.slots[first+i].extent;
        const uint32_t blocks=e->blocks<left?e->blocks:left;
        if(!blocks)break;
        m->run[i].lba=e->card_lba;m->run[i].blocks=blocks;
        m->runs=i+1u;left-=blocks;
    }
    return m->blocks && !left;
}
static void smash_menu_music_publish(void) {
    struct kui_smash_menu_music m;
    const size_t bytes=(size_t)(__smash_menu_music_stop-__smash_menu_music_start);
    memcpy(&m,__smash_menu_music_start,sizeof(m));
    if(m.magic!=KUI_SMASH_MENU_MUSIC_MAGIC || m.bytes!=sizeof(m) || bytes>KUI_SMASH_MENU_MUSIC_BYTES ||
       !smash_menu_music_runs(&m))return;
    /* What the menu calls (at the vertical blank, for the music, for its end,
     * and where it leaves), the end of its heap, and the three places where
     * it counts its sounds' ports, 0 to 63, round: channels 62 and 63 play
     * the music (mov #64,r3 becomes mov #62,r3). */
    const struct {uint32_t at,was,is;} word[]={
        {UINT32_C(0xac01031c),KUI_SMASH_MENU_VBLANK,m.vblank},
        {UINT32_C(0xac010c8c),KUI_SMASH_MENU_PLAY,m.play},
        {UINT32_C(0xac01109c),KUI_SMASH_MENU_STOP,m.stop},
        {UINT32_C(0xac0125ec),KUI_SMASH_MENU_UNHOOK,m.unhook},
        {UINT32_C(0xac012bac),UINT32_C(0x0d000000),KUI_SMASH_MENU_MUSIC_P1&UINT32_C(0x1fffffff)}};
    static const uint32_t ports[]={UINT32_C(0xac010cda),UINT32_C(0xac01100a),UINT32_C(0xac0111fe)};
    smash_menu_loader_purge(UINT32_C(0x8c010300),UINT32_C(0x8c012c00));
    for(unsigned i=0;i<sizeof(word)/sizeof(word[0]);i++)
        if(*(volatile const uint32_t *)(uintptr_t)word[i].at!=word[i].was)return;
    for(unsigned i=0;i<sizeof(ports)/sizeof(ports[0]);i++)
        if(*(volatile const uint16_t *)(uintptr_t)ports[i]!=0xe340u)return;
    smash_menu_loader_purge(KUI_SMASH_MENU_MUSIC_P1,KUI_SMASH_MENU_MUSIC_P1+KUI_SMASH_MENU_MUSIC_BYTES);
    uint8_t *to=(uint8_t *)(uintptr_t)(KUI_SMASH_MENU_MUSIC_P1|UINT32_C(0x20000000));
    memset(to,0,KUI_SMASH_MENU_MUSIC_BYTES);
    memcpy(to,__smash_menu_music_start,bytes);
    memcpy(to,&m,sizeof(m));
    for(unsigned i=0;i<sizeof(word)/sizeof(word[0]);i++)
        *(volatile uint32_t *)(uintptr_t)word[i].at=word[i].is;
    for(unsigned i=0;i<sizeof(ports)/sizeof(ports[0]);i++)
        *(volatile uint16_t *)(uintptr_t)ports[i]=0xe33eu;
}
