/* SPDX-License-Identifier: GPL-3.0-only */
/* The stage's part of Smash Pack's menu music on memory mapped at the
 * console's addresses: which map and which menu it takes, what it changes.
 * With a path, the owner's own menu program is the one that is changed. */
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include "kui/retail_image.h"
static struct kui_retail_manifest manifest;
static uint32_t purged[4][2];static unsigned purges;
static void smash_menu_loader_purge(uint32_t from,uint32_t to) {
    assert(purges<4u);purged[purges][0]=from;purged[purges++][1]=to;
}
#include "../src/loader/smash_menu_music_stage.inc"
__asm__(".section .rodata\n.balign 4\n.globl __smash_menu_music_start,__smash_menu_music_stop\n"
    "__smash_menu_music_start:\n.incbin \"" MUSIC_BIN "\"\n__smash_menu_music_stop:\n.previous\n");
#define MENU ((uint8_t *)(uintptr_t)UINT32_C(0xac010000))
#define HOME ((uint8_t *)(uintptr_t)UINT32_C(0xacffc000))
#define MENU_BYTES 0x40000u
static uint8_t before[MENU_BYTES];
static const uint32_t word_at[5]={0x1031c-0x10000,0x10c8c-0x10000,0x1109c-0x10000,0x125ec-0x10000,0x12bac-0x10000},
    word_was[5]={0x8c010120,0x8c03afdc,0x8c03b00c,0x8c03bab0,0x0d000000},
    port_at[3]={0xcda,0x100a,0x11fe};
static const char *game;
static void fill(void) {
    memset(MENU,0x33,MENU_BYTES);
    for(unsigned i=0;i<5;i++)memcpy(MENU+word_at[i],&word_was[i],4);
    for(unsigned i=0;i<3;i++){const uint16_t v=0xe340;memcpy(MENU+port_at[i],&v,2);}
    if(game) {
        FILE *f=fopen(game,"rb");assert(f);size_t n=fread(MENU,1,MENU_BYTES,f);assert(n==212324u);fclose(f);
    }
    memcpy(before,MENU,MENU_BYTES);memset(HOME,0xa5,KUI_SMASH_MENU_MUSIC_BYTES);
    memset(&manifest,0,sizeof(manifest));manifest.track_count=40;
    struct kui_retail_track *t=&manifest.slots[38].track;
    t->start_lba=464365;t->end_lba=485416;t->first_extent=43;t->extent_count=2;
    manifest.slots[43].extent=(struct kui_retail_extent){0,700000,50001};
    manifest.slots[44].extent=(struct kui_retail_extent){50001,900000,46702};
    purges=0;
}
static void untouched(void) {
    smash_menu_music_publish();
    assert(!memcmp(before,MENU,MENU_BYTES));
    for(unsigned i=0;i<KUI_SMASH_MENU_MUSIC_BYTES;i++)assert(HOME[i]==0xa5);
}
int main(int argc,char **argv) {
    game=argc>1?argv[1]:NULL;
    assert(mmap(MENU,MENU_BYTES,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0)==(void *)MENU);
    assert(mmap(HOME,KUI_SMASH_MENU_MUSIC_BYTES,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0)==(void *)HOME);
    const size_t bytes=(size_t)(__smash_menu_music_stop-__smash_menu_music_start);
    fill();smash_menu_music_publish();
    struct kui_smash_menu_music m;memcpy(&m,HOME,sizeof(m));
    assert(m.blocks==21051u*2352u/512u && m.runs==2 && m.run[0].lba==700000 && m.run[0].blocks==50001 &&
        m.run[1].lba==900000 && m.run[1].blocks==m.blocks-50001u && !m.run[2].blocks);
    assert(!memcmp(HOME+sizeof(m),__smash_menu_music_start+sizeof(m),bytes-sizeof(m)));
    for(size_t i=bytes;i<KUI_SMASH_MENU_MUSIC_BYTES;i++)assert(!HOME[i]);
    const uint32_t is[5]={m.vblank,m.play,m.stop,m.unhook,0x0cffc000};
    for(unsigned i=0;i<5;i++) {
        uint32_t v;memcpy(&v,MENU+word_at[i],4);assert(v==is[i]);memcpy(MENU+word_at[i],&word_was[i],4);
        if(i<4)assert(v>=KUI_SMASH_MENU_MUSIC_P1+sizeof(m) && v<KUI_SMASH_MENU_MUSIC_P1+bytes && !(v&1u));
    }
    for(unsigned i=0;i<3;i++) {
        uint16_t v;memcpy(&v,MENU+port_at[i],2);assert(v==0xe33e);v=0xe340;memcpy(MENU+port_at[i],&v,2);
    }
    assert(!memcmp(before,MENU,MENU_BYTES));     /* eight places, and nothing else */
    assert(purges==2 && purged[0][0]<=0x8c01031c && purged[0][1]>0x8c012bac &&
        purged[1][0]==0x8cffc000 && purged[1][1]==0x8d000000);
    /* Whatever does not fit leaves the menu as it was. */
    fill();manifest.slots[38].track.extent_count=0;untouched();
    fill();manifest.slots[38].track.extent_count=9;untouched();
    fill();manifest.slots[38].track.control=4;untouched();
    fill();manifest.slots[38].track.first_extent|=0x100;untouched();
    fill();manifest.slots[44].extent.blocks=40000;untouched();
    fill();manifest.track_count=38;untouched();
    for(unsigned i=0;i<5;i++) {
        fill();MENU[word_at[i]]^=1;before[word_at[i]]^=1;untouched();
    }
    for(unsigned i=0;i<3;i++) {
        fill();MENU[port_at[i]]^=1;before[port_at[i]]^=1;untouched();
    }
    printf("Smash menu music stage: OK (%s)\n",game?"the owner's own menu":"authored menu");
    return 0;
}
