/* SPDX-License-Identifier: GPL-3.0-only */
/* The music of Smash Pack's menu (docs/smash-menu-music-spec.md).
 *
 * The menu asks the drive for one audio track, over and over, and ends it
 * before it starts a game. The stage has the menu call the four functions
 * below where it called its library; each does the music's part and then
 * what the menu asked for. At every vertical blank the player reads up to
 * eight blocks of the track from the card, when the menu's own disc reader
 * is at rest, and writes them as 16-bit samples into a ring in the sound
 * memory the menu leaves free. Channels 62 and 63 play the ring: the menu's
 * own sounds are kept to ports 0 to 61 by the stage. */
#include <stdbool.h>
#include <stdint.h>
#include "kui/smash_menu_loader.h"
#include "kui/smash_menu_music.h"
#include "kui/toy_pilot_clock.h"

#define FRAMES 65408u          /* the ring, a whole number of blocks; the chip's loop end has 16 bits */
#define BLOCK_FRAMES 128u
#define PRIME_FRAMES 8192u     /* written before the ring is keyed on: 0.19 s */
/* Left free behind the chip, and the least lead it may have: the two clocks
 * are two crystals, and the track is under five minutes long. */
#define CLEAR_FRAMES 3072u
#define VISIT_BLOCKS 8u        /* a vertical blank's most; the music takes 5.7 of them */
#define QUIET_BLOCKS 64u       /* silence after the track, before it begins again */
/* TMU0 counts 31,172 while the chip plays three sectors of 588 frames
 * (include/kui/toy_cdda_player.h). */
#define TICKS 31172u
#define TICK_FRAMES 1764u
#define TICKS_MOST 1562500u    /* two seconds: the ring ran dry long before */
#define SOUND UINT32_C(0xa0800000)
#define RING UINT32_C(0x100000)
#define PLANE UINT32_C(0x20000)
#define CHANNEL(side) (UINT32_C(0xa0700000)+0x80u*(62u+(side)))
#define FIFO UINT32_C(0xa05f688c)
#define G2_DMA UINT32_C(0xa05f7800)
#define FIFO_POLLS 40000u
#define KEY_LOOP 0x0200u
#define KEY_ON 0x4000u
#define KEY_EXECUTE 0x8000u

extern int kui_smash_menu_music_vblank(int);
extern int kui_smash_menu_music_play(uint32_t,uint32_t,uint32_t,uint32_t);
extern int kui_smash_menu_music_stop(void);
extern int kui_smash_menu_music_unhook(uint32_t);
#ifdef KUI_SMASH_MENU_MUSIC_HOST_TEST
extern uint32_t music_test_read(uint32_t,unsigned);
extern void music_test_write(uint32_t,uint32_t);
extern uint32_t music_test_mask(void);
extern void music_test_unmask(uint32_t);
extern uint32_t music_test_card(uint32_t,uint8_t *,uint32_t);
extern int music_test_menu(uint32_t,uint32_t,uint32_t,uint32_t,uint32_t);
#define read32(a) music_test_read((a),4u)
#define read16(a) music_test_read((a),2u)
#define read8(a) music_test_read((a),1u)
#define write32 music_test_write
#define mask music_test_mask
#define unmask music_test_unmask
#define card music_test_card
#define menu(f,a,b,c,d) music_test_menu(KUI_SMASH_MENU_##f,(a),(b),(c),(d))
#define ENTRY(f) 0u
#else
#define read32(a) (*(volatile const uint32_t *)(uintptr_t)(a))
#define read16(a) (*(volatile const uint16_t *)(uintptr_t)(a))
#define read8(a) (*(volatile const uint8_t *)(uintptr_t)(a))
#define write32(a,v) (*(volatile uint32_t *)(uintptr_t)(a)=(v))
static inline uint32_t mask(void) {
    uint32_t sr;
    __asm__ volatile("stc sr,%0":"=r"(sr)::"memory");
    __asm__ volatile("ldc %0,sr"::"r"(sr|0xf0u):"memory");
    return sr;
}
static inline void unmask(uint32_t sr) {
    __asm__ volatile("ldc %0,sr"::"r"(sr):"memory");
}
#define card(lba,out,count) ((uint32_t (*)(uint32_t,uint8_t *,uint32_t))(uintptr_t)KUI_SMASH_MENU_LOADER_RAW_P2)(lba,out,count)
#define menu(f,a,b,c,d) ((int (*)(uint32_t,uint32_t,uint32_t,uint32_t))(uintptr_t)KUI_SMASH_MENU_##f)(a,b,c,d)
#define ENTRY(f) ((uint32_t)(uintptr_t)(f))
#endif

struct kui_smash_menu_music kui_smash_menu_music __attribute__((used,section(".config")))={
    .magic=KUI_SMASH_MENU_MUSIC_MAGIC,.bytes=sizeof(struct kui_smash_menu_music),
    .vblank=ENTRY(kui_smash_menu_music_vblank),.play=ENTRY(kui_smash_menu_music_play),
    .stop=ENTRY(kui_smash_menu_music_stop),.unhook=ENTRY(kui_smash_menu_music_unhook)};
/* playing: the menu asked for the track. block: the next one of the track,
 * and, in the card's run, left. written and played: frames since the ring
 * was last begun. */
struct music {
    uint32_t playing,keyed,programmed;
    uint32_t block,run,at;
    uint32_t ring_at,written,played,tick,rest;
};
struct music kui_smash_menu_music_state;
static uint32_t buffer[VISIT_BLOCKS*128u] __attribute__((aligned(32)));
#define C kui_smash_menu_music
#define M kui_smash_menu_music_state

static bool clock_runs(void) {
    return kui_toy_pilot_clock_profile(read16(UINT32_C(0xffc00000)),read32(UINT32_C(0xffd80008)),
        read16(UINT32_C(0xffd80010)),read8(UINT32_C(0xffd80004)));
}
/* The sound chip's bus takes eight words at once. One that stays full ends
 * the music, never the menu. */
static bool room(void) {
    for(uint32_t n=0u;n<FIFO_POLLS;++n)if(!(read32(FIFO)&0x31u))return true;
    M.playing=0u;
    return false;
}
static uint32_t first(unsigned side) {
    return KEY_LOOP|(RING+side*PLANE)>>16;
}
static void quiet(void) {
    M.ring_at=M.written=M.played=M.rest=0u;
    if(!M.keyed)return;
    M.keyed=0u;
    (void)room();
    for(unsigned side=0u;side<2u;++side)write32(CHANNEL(side)+0x24u,0u);
    write32(CHANNEL(0u),first(0u));
    write32(CHANNEL(1u),first(1u)|KEY_EXECUTE);
}
static void sound(void) {
    /* From +0x10, as the CD music readers have them (src/loader/toy_cdda_output.c):
     * the envelope at once and held, the chip's own 44,100 Hz, the level and
     * side, the filter open. */
    static const uint16_t image[14]={0x1fu,0x1fu,0u,0x4210u,0u,0u,4u,0x1fffu,0x1fffu,0x1fffu,0x1fffu,0x1fffu,0u,0u};
    if(!room())return;
    write32(CHANNEL(0u),0u);
    write32(CHANNEL(1u),KEY_EXECUTE);
    for(unsigned side=0u;side<2u;++side) {
        const uint32_t at=CHANNEL(side);
        if(!room())return;
        write32(at+4u,(RING+side*PLANE)&0xffffu);
        write32(at+8u,0u);
        write32(at+0xcu,FRAMES);
        for(unsigned i=0u;i<14u;++i) {
            if(!(i&7u) && !room())return;
            write32(at+0x10u+4u*i,i==5u?(side?0x0f0fu:0x0f1fu):image[i]);
        }
    }
    if(!room())return;
    M.keyed=1u;
    write32(CHANNEL(0u),first(0u)|KEY_ON);
    write32(CHANNEL(1u),first(1u)|KEY_ON|KEY_EXECUTE);
    M.tick=read32(UINT32_C(0xffd8000c));
}
/* Two frames at a time: the left plane's word and the right plane's. The
 * ring's first two stand once more behind its last, for the chip's loop. */
static void pour(uint32_t blocks) {
    const uint32_t *from=buffer;
    for(uint32_t n=blocks*(BLOCK_FRAMES/2u);n;--n,from+=2) {
        if(!(n&3u) && !room())return;
        const uint32_t to=SOUND+RING+2u*M.ring_at;
        const uint32_t left=(from[0]&0xffffu)|from[1]<<16,right=from[0]>>16|(from[1]&UINT32_C(0xffff0000));
        write32(to,left);
        write32(to+PLANE,right);
        if(!M.ring_at) {
            if(!room())return;
            write32(to+2u*FRAMES,left);
            write32(to+PLANE+2u*FRAMES,right);
        }
        M.ring_at+=2u;
        if(M.ring_at>=FRAMES)M.ring_at=0u;
    }
}
static void begin(void) {
    M.block=M.run=M.at=0u;
}
static void work(void) {
    const uint32_t end=C.blocks+QUIET_BLOCKS;
    if(M.keyed) {
        const uint32_t now=read32(UINT32_C(0xffd8000c)),ticks=M.tick-now;
        M.tick=now;
        if(ticks<TICKS_MOST) {
            M.rest+=ticks*TICK_FRAMES;
            M.played+=M.rest/TICKS;
            M.rest%=TICKS;
        }
        /* The track is over, or the card was the menu's for too long: the
         * ring begins again, at the track's start or where it stood. */
        if(ticks>=TICKS_MOST || M.played+CLEAR_FRAMES>=M.written) {
            quiet();
            if(M.block>=end)begin();
        }
    }
    uint32_t count=(FRAMES-CLEAR_FRAMES-(M.written-M.played))/BLOCK_FRAMES;
    if(count>VISIT_BLOCKS)count=VISIT_BLOCKS;
    if(M.block<C.blocks) {
        const uint32_t left=C.run[M.run].blocks-M.at;
        if(count>left)count=left;
        if(M.programmed && count>2u)count=2u;
        if(!count)return;
        /* Refused: the menu's reader is at work. Lost: this block comes
         * again at the next vertical blank, by programmed transfers. */
        if(card(C.run[M.run].lba+M.at,(uint8_t *)buffer,
            count|KUI_SMASH_MENU_MUSIC_SOFT|(M.programmed?KUI_SMASH_MENU_MUSIC_PROGRAMMED:0u))) {
            M.programmed=1u;
            return;
        }
        M.programmed=0u;
        M.at+=count;
        if(M.at>=C.run[M.run].blocks) {M.at=0u;++M.run;}
    } else {
        if(count>end-M.block)count=end-M.block;
        for(uint32_t i=0u;i<count*128u;++i)((volatile uint32_t *)buffer)[i]=0u;
    }
    M.block+=count;
    M.written+=count*BLOCK_FRAMES;
    pour(count);
    if(!M.keyed && M.playing && (M.written>=PRIME_FRAMES || M.block>=end))sound();
}
int kui_smash_menu_music_vblank(int argument) {
    const int result=menu(VBLANK,(uint32_t)argument,0u,0u,0u);
    if(M.playing) {
        const uint32_t sr=mask();
        bool free=true;
        for(uint32_t at=G2_DMA;at<G2_DMA+0x80u;at+=0x20u)
            if((read32(at+0x14u)|read32(at+0x18u))&1u)free=false;
        if(free) {
            if(clock_runs())work();
            else M.playing=0u;
            if(!M.playing)quiet();
        }
        unmask(sr);
    }
    return result;
}
static void end_music(void) {
    const uint32_t sr=mask();
    M.playing=0u;
    quiet();
    unmask(sr);
}
int kui_smash_menu_music_play(uint32_t from,uint32_t to,uint32_t repeat,uint32_t offset) {
    end_music();
    const int result=menu(PLAY,from,to,repeat,offset);
    begin();
    M.programmed=0u;
    M.playing=from==KUI_SMASH_MENU_MUSIC_TRACK && C.blocks;
    return result;
}
int kui_smash_menu_music_stop(void) {
    end_music();
    return menu(STOP,0u,0u,0u,0u);
}
int kui_smash_menu_music_unhook(uint32_t handler) {
    end_music();
    return menu(UNHOOK,handler,0u,0u,0u);
}
