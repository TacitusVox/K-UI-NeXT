/* SPDX-License-Identifier: GPL-3.0-only */
/* Virtua Cop 2's CD music in Sega Smash Pack (docs/smash-vc2-music-spec.md).
 *
 * The game asks the drive to play from one place of the disc to another and
 * asks again when that time is over. Its requests pass the tap, which notes
 * them; they then go to K-UI's disc reader as before. The music itself is
 * made at the game's controller visits, about sixty a second: what the card
 * has sent since the last visit is checked and written as 16-bit samples into
 * a ring in the last 64 KiB of sound memory, and one long reception of the
 * next blocks is started, which needs no processor until the next visit.
 * Channels 46 and 47 play the ring; the sound driver leaves them free.
 *
 * The card is borrowed from the game's reader for that one reception (the
 * save helper's loan). It goes back at once when the game calls the drive,
 * and before each visit's save work.
 *
 * All state and the player's stack are used through the uncached alias, as
 * the save helper's are; only the bank and one block's samples are cached. */
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "kui/vc2_music.h"
#include "retail_async.h"
#include "kui/vc2_ce_vmu_loan.h"

#define FRAMES 16256u          /* the ring: 127 blocks */
#define BLOCK_FRAMES 128u
#define PRIME_FRAMES 6144u     /* written before the channels are keyed on: 139 ms */
#define CLEAR_FRAMES 2048u     /* the least lead: 46 ms, two visits and a half */
#define TAIL_FRAMES 4096u      /* silence behind the last frame */
#define SECTOR_FRAMES 588u
#define RUN_MOST 16u           /* blocks of one reception; the music takes 5.7 a visit */
#define RUN_LEAST 8u
#define WIRE_BLOCK 515u
#define WIRE_SPARE 1024u       /* the card's wait before the first block, and its gaps */
#define BANK_BYTES 9280u       /* RUN_MOST blocks and the spare, whole cache lines */
#define SLOW_RUNS 8u           /* receptions at half speed after a lost byte */
#define FAILS_MOST 120u        /* visits in a row without a block: two seconds */
#define LOST_MOST 16u          /* times the channels may be taken in one play */
/* Timer 2 counts 498,752 while the chip plays three sectors: the rate of
 * include/kui/toy_cdda_player.h at a quarter of the peripheral clock. */
#define TICKS 498752u
#define TICK_FRAMES 1764u
#define TICK_PART 2000u        /* keeps the product in 32 bits */
#define TICKS_MOST 25000000u   /* two seconds */
#define CALL_TICKS 12469u      /* a millisecond */
#define SOUND UINT32_C(0xa0800000)
#define RING UINT32_C(0x1f0000)
#define PLANE UINT32_C(0x8000)
#define CHANNEL(side) (UINT32_C(0xa0700000)+0x80u*(46u+(side)))
#define CD_LEVEL UINT32_C(0xa0702040)
#define FIFO UINT32_C(0xa05f688c)
#define G2_DMA UINT32_C(0xa05f7800)
#define FIFO_POLLS 40000u
#define KEY_LOOP 0x0200u
#define KEY_ON 0x4000u
#define KEY_EXECUTE 0x8000u
#define LEVEL_BITS 0x0f1fu
enum {GD_REQUEST=0,GD_CHECK=1,GD_EXEC=2};
enum {GD_PLAY_SECTORS=21,GD_PAUSE=22,GD_RELEASE=23,GD_SEEK=27,GD_STOP=33};

#ifdef KUI_VC2_MUSIC_HOST_TEST
extern uint32_t music_test_read(uint32_t,unsigned);
extern void music_test_write(uint32_t,uint32_t);
extern uint32_t music_test_mask(void);
extern void music_test_unmask(uint32_t);
extern int music_test_loan_begin(struct kui_loader_sd *);
extern int music_test_loan_end(bool);
extern uint8_t music_test_bank[];
extern const struct kui_vc2_music_table music_test_table;
extern void music_test_purge(uint32_t);
extern enum kui_sci_stream_result music_test_run(uint32_t,uint32_t,bool);
#define read32(a) music_test_read((a),4u)
#define read16(a) music_test_read((a),2u)
#define read8(a) music_test_read((a),1u)
#define write32 music_test_write
#define mask music_test_mask
#define unmask music_test_unmask
#define bank music_test_bank
#define table music_test_table
#define purge music_test_purge
#define receive(lba,bytes,slow) music_test_run((lba),(bytes),(slow))
#define private_call(f) (f)()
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
static uint8_t bank[BANK_BYTES] __attribute__((aligned(32),section(".cached")));
const struct kui_vc2_music_table kui_vc2_music_table __attribute__((used,section(".table")))={0};
#define table (*(const volatile struct kui_vc2_music_table *)&kui_vc2_music_table)
/* The receiver writes memory behind the cache: no line of the bank may be in
 * it from here on until the reception has ended. */
static void purge(uint32_t bytes) {
    for(uint32_t at=0u;at<bytes;at+=32u)__asm__ volatile("ocbi @%0"::"r"(bank+at):"memory");
}
#define receive(lba,bytes,slow) kui_sci_stream_run((lba),(uint32_t)(uintptr_t)bank,(bytes),(slow))
extern void kui_vc2_music_private(void (*)(void));
#define private_call(f) kui_vc2_music_private(f)
#endif

struct kui_vc2_music_card kui_retail_async_region;
/* asked, from, to, playing and paused are the tap's. busy: someone is on the
 * private stack. held: the card is ours. wanted: the game
 * calls the drive, since called.
 * base: the frame of the request the ring began with; written, played and
 * ring_at count from there. left: frames of the request not yet in the ring. */
static struct {
    struct kui_loader_sd card;
    uint32_t busy,held,wanted,called,off;
    uint32_t asked,from,to,playing,paused,seen;
    uint32_t track,total,base,left;
    uint32_t extent,extent_at,skip;
    uint32_t keyed,ring_at,written,played,tick,rest,lost,level[2],level_seen;
    uint32_t bank_at,bank_end,bank_blocks,slow,fails;
} M;
static uint32_t block[BLOCK_FRAMES] __attribute__((aligned(32),section(".cached")));
static uint16_t crc_table[256] __attribute__((section(".cached")));
#ifdef KUI_VC2_MUSIC_HOST_TEST
#define loan_begin music_test_loan_begin
#define loan_end music_test_loan_end
#else
/* The loan writes the card's record only to the save worker's stack. What
 * stood there is put back: that worker may be waiting with the stack in use. */
extern uint8_t __kui_vmu_worker_stack_bottom[] __asm__("__kui_vmu_worker_stack_bottom");
static int loan_begin(struct kui_loader_sd *out) {
    uint32_t saved[(sizeof(struct kui_loader_sd)+3u)/4u];
    volatile uint32_t *const area=(volatile uint32_t *)__kui_vmu_worker_stack_bottom;
    for(unsigned i=0u;i<sizeof(saved)/4u;++i)saved[i]=area[i];
    const int result=kui_vc2_ce_vmu_loan_begin((struct kui_loader_sd *)(void *)__kui_vmu_worker_stack_bottom);
    if(!result)for(unsigned i=0u;i<sizeof(saved)/4u;++i)((uint32_t *)(void *)out)[i]=area[i];
    for(unsigned i=0u;i<sizeof(saved)/4u;++i)area[i]=saved[i];
    return result;
}
#define loan_end kui_vc2_ce_vmu_loan_end
#endif

/* ------------------------------------------------------------- the card --- */

/* The reception ends here, whatever has come in, and the card goes back. */
static void give_back(void) {
    if(!M.held)return;
    const uint32_t sr=mask();
    if(kui_sci_stream_busy()) {
        if(kui_sci_stream_wait()==KUI_SCI_STREAM_OVERRUN)M.slow=SLOW_RUNS+1u;
        M.bank_end=kui_sci_stream_stored();
    }
    /* A card that does not take its stop command is asked three times more. */
    for(unsigned n=0u;n<4u && kui_sci_stream_stop()!=KUI_SCI_STREAM_OK;++n)
        if(!kui_sci_sd_healthy())break;
    if(!kui_sci_sd_healthy())M.off=1u;
    kui_sci_sd_release();
    unmask(sr);
    M.held=0u;
    if(loan_end(true))M.off=1u;
}
static void take(void) {
    if(M.wanted && M.called-read32(UINT32_C(0xffd80024))<CALL_TICKS)return;
    M.wanted=0u;
    if(M.bank_end || !M.left)return;
    const uint32_t space=(FRAMES-CLEAR_FRAMES-(M.written-M.played))/BLOCK_FRAMES;
    const uint32_t need=(M.skip+M.left+BLOCK_FRAMES-1u)/BLOCK_FRAMES;
    uint32_t count=RUN_MOST;
    if(count>need)count=need;
    if(space<count) {
        if(space<RUN_LEAST)return;
        count=space;
    }
    if(M.extent>=table.extents) {M.off=1u;return;}
    const uint32_t here=table.extent[M.extent].blocks-M.extent_at;
    if(count>here)count=here;
    /* The card's port raises no interrupt in this game; were it let to, a
     * reception's end would reach Windows CE, which has no use for it. */
    if(read16(UINT32_C(0xffd00008))&0xf0u) {M.off=1u;return;}
    const int lent=loan_begin(&M.card);
    if(lent) {
        if(lent==2)M.off=1u;
        return;
    }
    M.held=1u;
    if(++M.fails>FAILS_MOST)M.total=0u;
    const uint32_t sr=mask();
    if(kui_sci_sd_acquire()==KUI_LOADER_SD_OK) {
        if(kui_sci_stream_open(&M.card,bank,bank,false)==KUI_SCI_STREAM_OK) {
            const uint32_t bytes=(count*WIRE_BLOCK+WIRE_SPARE)&~31u;
            purge(bytes);
            M.bank_at=0u;
            M.bank_blocks=count;
            if(M.slow)--M.slow;
            (void)receive(table.extent[M.extent].lba+M.extent_at,bytes,M.slow!=0u);
        }
        unmask(sr);
        if(!kui_sci_stream_busy())give_back();
        return;
    }
    unmask(sr);
    M.held=0u;
    if(loan_end(true))M.off=1u;
}

/* ------------------------------------------------------- the sound chip --- */

/* Eight words at once at most, and none while a transfer of the game's has
 * the bus. A bus that stays full ends the music, never the game. */
static bool room(void) {
    for(uint32_t n=0u;n<FIFO_POLLS;++n)if(!(read32(FIFO)&0x31u))return true;
    M.off=1u;
    return false;
}
/* Only the start word says that a transfer runs. The game's SNDCORE.DLL never
 * sets the bit that clears the enable word at the end, and clears that word
 * itself only right before its next transfer: it stays 1 between them. */
static bool bus(void) {
    for(uint32_t at=G2_DMA;at<G2_DMA+0x80u;at+=0x20u)
        if(read32(at+0x18u)&1u)return false;
    return room();
}
static uint32_t first(unsigned side) {
    return KEY_LOOP|(RING+side*PLANE)>>16;
}
/* Only channels that still name the ring are keyed off. */
static bool quiet(void) {
    if(!M.keyed)return true;
    const uint32_t sr=mask();
    const bool free=bus();
    if(free) {
        uint32_t ours=0u;
        for(unsigned side=0u;side<2u;++side)
            if(!((read32(CHANNEL(side))^first(side))&0x07ffu))ours|=1u<<side;
        (void)room();
        for(unsigned side=0u;side<2u;++side)if(ours>>side&1u) {
            write32(CHANNEL(side)+0x24u,0u);
            write32(CHANNEL(side),first(side)|KEY_EXECUTE);
        }
        M.keyed=0u;
    }
    unmask(sr);
    return free;
}
/* The level and side the game gives the disc's two inputs. They hold the same
 * bits as a channel's own. Until the game has set one, the full level. */
static void levels(void) {
    uint32_t level[2];
    for(unsigned side=0u;side<2u;++side)level[side]=read32(CD_LEVEL+4u*side)&LEVEL_BITS;
    if((level[0]|level[1])&0x0f00u)M.level_seen=1u;
    for(unsigned side=0u;side<2u;++side) {
        if(!M.level_seen)level[side]=side?0x0f0fu:0x0f1fu;
        else if(!(level[side]&0x0f00u))level[side]=0u;
        if(level[side]==M.level[side])continue;
        M.level[side]=level[side];
        if(M.keyed && room())write32(CHANNEL(side)+0x24u,level[side]);
    }
}
static bool ours(void) {
    for(unsigned side=0u;side<2u;++side) {
        const uint32_t word=read32(CHANNEL(side));
        if(((word^first(side))&0x07ffu) || !(word&KEY_ON))return false;
    }
    return true;
}
static void sound(void) {
    /* From +0x10, as the CD music readers have them (src/loader/toy_cdda_output.c). */
    static const uint16_t image[14]={0x1fu,0x1fu,0u,0x4210u,0u,0u,4u,0x1fffu,0x1fffu,0x1fffu,0x1fffu,0x1fffu,0u,0u};
    const uint32_t sr=mask();
    if(bus()) {
        write32(CHANNEL(0u),0u);
        write32(CHANNEL(1u),KEY_EXECUTE);
        for(unsigned side=0u;side<2u;++side) {
            const uint32_t at=CHANNEL(side);
            (void)room();
            write32(at+4u,(RING+side*PLANE)&0xffffu);
            write32(at+8u,0u);
            write32(at+0xcu,FRAMES);
            for(unsigned i=0u;i<14u;++i) {
                if(!(i&7u))(void)room();
                write32(at+0x10u+4u*i,i==5u?M.level[side]:image[i]);
            }
        }
        if(room()) {
            write32(CHANNEL(0u),first(0u)|KEY_ON);
            write32(CHANNEL(1u),first(1u)|KEY_ON|KEY_EXECUTE);
            M.keyed=1u;
            M.tick=read32(UINT32_C(0xffd80024));
            M.rest=0u;
        }
    }
    unmask(sr);
}
/* frames of data from the word at from, two at a time: the left plane's word
 * and the right plane's. The ring's first two stand once more behind its last,
 * for the chip's loop. from NULL: silence. False: the bus is the game's, and
 * the same frames come again. */
static bool pour(const uint32_t *from,uint32_t frames) {
    uint32_t at=M.ring_at;
    while(frames) {
        uint32_t some=frames>32u?32u:frames;
        frames-=some;
        const uint32_t sr=mask();
        bool open=bus();
        for(;open && some;some-=2u) {
            uint32_t a=0u,b=0u;
            if(from) {a=from[0];b=from[1];from+=2;}
            const uint32_t left=(a&0xffffu)|b<<16,right=a>>16|(b&UINT32_C(0xffff0000));
            if(!(some&7u) && !room()) {open=false;break;}
            write32(SOUND+RING+2u*at,left);
            write32(SOUND+RING+PLANE+2u*at,right);
            if(!at) {
                if(!room()) {open=false;break;}
                write32(SOUND+RING+2u*FRAMES,left);
                write32(SOUND+RING+PLANE+2u*FRAMES,right);
                (void)room();
            }
            at+=2u;
            if(at>=FRAMES)at=0u;
        }
        unmask(sr);
        if(!open)return false;
    }
    M.ring_at=at;
    return true;
}

/* ------------------------------------------------------------ the music --- */

/* The ring begins with this frame of the request. */
static void begin(uint32_t frame) {
    frame&=~3u;
    M.ring_at=M.written=M.played=M.bank_end=0u;
    M.base=frame;
    M.left=M.total-frame;
    if(!M.left)return;
    const volatile struct kui_vc2_music_track *t=&table.track[M.track];
    const uint32_t byte=(M.from-t->fad)*2352u+4u*frame;
    uint32_t at=byte/512u,i=t->first;
    M.skip=(byte%512u)/4u;
    for(;i<t->first+t->count && at>=table.extent[i].blocks;++i)at-=table.extent[i].blocks;
    if(i>=t->first+t->count || i>=KUI_VC2_MUSIC_EXTENTS) {M.left=0u;M.total=0u;return;}
    M.extent=i;
    M.extent_at=at;
}
/* The audio track the request begins in; the music ends with that track. */
static bool locate(void) {
    for(uint32_t i=0u;i<table.tracks && i<KUI_VC2_MUSIC_TRACKS;++i) {
        const uint32_t fad=table.track[i].fad,end=fad+table.track[i].sectors;
        if(M.from<fad || M.from>=end)continue;
        const uint32_t to=M.to<end?M.to:end;
        if(to<=M.from)return false;
        M.track=i;
        M.total=(to-M.from)*SECTOR_FRAMES;
        return true;
    }
    return false;
}
static bool clock(void) {
    /* Timer 2 as this game's Windows CE leaves it: running free, a quarter
     * of the peripheral clock. */
    if(!(read8(UINT32_C(0xffd80004))&4u) || (read16(UINT32_C(0xffd80028))&7u) ||
       read32(UINT32_C(0xffd80020))!=UINT32_MAX)return false;
    const uint32_t now=read32(UINT32_C(0xffd80024));
    uint32_t ticks=M.tick-now;
    M.tick=now;
    if(!M.keyed)return true;
    if(ticks>TICKS_MOST)ticks=TICKS_MOST;
    while(ticks) {
        const uint32_t part=ticks>TICK_PART?TICK_PART:ticks;
        ticks-=part;
        M.rest+=part*TICK_FRAMES;
        while(M.rest>=TICKS) {M.rest-=TICKS;++M.played;}
    }
    return true;
}
static uint32_t check(const uint8_t *from) {
    uint32_t crc=0u;
    uint8_t *to=(uint8_t *)block;
    for(unsigned n=0u;n<512u;++n) {
        const uint8_t byte=from[n];
        to[n]=byte;
        crc=(crc<<8 ^ crc_table[(crc>>8 ^ byte)&0xffu])&0xffffu;
    }
    return crc;
}
/* The blocks the last reception brought, as far as they are whole and right.
 * False: the sound chip's bus is the game's; they wait in the bank. */
static bool sort(void) {
    while(M.bank_end && M.bank_blocks && M.left) {
        uint32_t at=M.bank_at;
        while(at<M.bank_end && bank[at]==0xffu)++at;
        if(at+WIRE_BLOCK>M.bank_end || bank[at]!=0xfeu)break;
        if(check(bank+at+1u)!=((uint32_t)bank[at+513u]<<8|bank[at+514u])) {
            M.slow=SLOW_RUNS+1u;
            break;
        }
        uint32_t frames=BLOCK_FRAMES-M.skip;
        if(frames>M.left)frames=M.left;
        if(!pour(block+M.skip,frames))return false;
        M.fails=M.skip=0u;
        M.written+=frames;
        M.left-=frames;
        M.bank_at=at+WIRE_BLOCK;
        --M.bank_blocks;
        if(++M.extent_at>=table.extent[M.extent].blocks) {M.extent_at=0u;++M.extent;}
    }
    M.bank_end=0u;
    return true;
}
static void work(void) {
    if(M.off) {(void)quiet();return;}
    if(M.seen!=M.asked) {
        if(!quiet())return;
        /* The request as one piece: the tap may be noting another. */
        const uint32_t sr=mask();
        M.seen=M.asked;
        M.total=M.fails=M.lost=0u;
        if(M.playing && !locate())M.total=0u;
        unmask(sr);
        begin(0u);
    }
    if(!M.playing || M.paused) {
        if(M.written) {
            (void)clock();
            const uint32_t at=M.base+M.played;
            if(quiet() && M.total)begin(at<M.total?at:M.total);
        }
        return;
    }
    if(!M.total)return;
    const uint32_t sr=mask();
    const bool free=bus();
    bool held=true;
    if(free) {
        levels();
        held=!M.keyed || ours();
    }
    unmask(sr);
    if(!clock()) {M.off=1u;(void)quiet();return;}
    if(!free)return;
    const uint32_t at=M.base+M.played;
    if(M.keyed && at>=M.total) {
        if(quiet())M.total=0u;
        return;
    }
    if(!held || (M.keyed && M.left && M.played+CLEAR_FRAMES>=M.written)) {
        /* The sound driver began anew, or the card was the game's for too
         * long: again from the frame at the speaker. */
        if(!held) {
            M.keyed=0u;
            if(++M.lost>LOST_MOST) {M.total=0u;return;}
        } else if(!quiet())return;
        begin(at);
    }
    if(!sort())return;
    if(!M.left && M.written+M.base<M.total+TAIL_FRAMES && FRAMES-CLEAR_FRAMES-(M.written-M.played)>=1024u) {
        if(!pour(NULL,1024u))return;
        M.written+=1024u;
    }
    if(!M.keyed && (M.written>=PRIME_FRAMES || (!M.left && M.written+M.base>=M.total+TAIL_FRAMES)))sound();
}
static void visit(void) {
    work();
    if(!M.off && M.playing && !M.paused && M.total && M.seen==M.asked)take();
    if(M.wanted || M.off)give_back();
}

/* --------------------------------------------------------- the entrances --- */

static bool enter(void) {
    const uint32_t sr=mask();
    const bool alone=!M.busy && !(sr&0xf0u);
    if(alone)M.busy=1u;
    unmask(sr);
    return alone;
}
void kui_vc2_music_before(void);
void kui_vc2_music_before(void) {
    if(!M.held || !enter())return;
    private_call(give_back);
    M.busy=0u;
}
void kui_vc2_music_after(void);
void kui_vc2_music_after(void) {
    if(!enter())return;
    private_call(visit);
    M.busy=0u;
}
/* On the way back to the menu, interrupts masked, again and again until the
 * card and the channels are free. The card comes back at the next visit. */
uint32_t kui_vc2_music_finish(void);
uint32_t kui_vc2_music_finish(void) {
    M.off=1u;
    return !M.busy && !M.held && quiet();
}
/* Before a call of the game's to the drive, on the caller's own stack. */
void kui_vc2_music_call(uint32_t,const uint32_t *,uint32_t);
void kui_vc2_music_call(uint32_t command,const uint32_t *parameters,uint32_t function) {
    if(function==GD_CHECK || function==GD_EXEC)return;
    if(function==GD_REQUEST) {
        const uint32_t from=command==GD_PLAY_SECTORS?parameters[0]:0u,to=command==GD_PLAY_SECTORS?parameters[1]:0u;
        const uint32_t sr=mask();
        if(command==GD_PLAY_SECTORS) {
            M.from=from;M.to=to;
            M.playing=1u;M.paused=0u;
            ++M.asked;
        } else if(command==GD_PAUSE)M.paused=1u;
        else if(command==GD_RELEASE)M.paused=0u;
        else if(command==GD_STOP || command==GD_SEEK)M.playing=0u;
        unmask(sr);
    }
    /* The reader's own entry follows. A visit in the next millisecond leaves
     * the card alone, so that it does not find it lent again. */
    M.called=read32(UINT32_C(0xffd80024));
    M.wanted=1u;
    if(!M.held || !enter())return;
    private_call(give_back);
    M.busy=0u;
}

#ifndef KUI_VC2_MUSIC_HOST_TEST
#include "kui/vc2_ce_maple_profile.h"
extern uint8_t __vc2_music_bss[] __asm__("__vc2_music_bss"),__vc2_music_bss_end[] __asm__("__vc2_music_bss_end");
extern void kui_vc2_music_tap(void);
extern void kui_vc2_music_wrapper(void);
extern void kui_armada_ce_maple_hook(void);
#define P2(at) ((uintptr_t)(at)|UINT32_C(0x20000000))
#define BODY(at) ((volatile uint32_t *)P2(at))
#define BRIDGE_CALLBACK (KUI_VC2_CE_MAPLE_PADDING_P1+0x54u)
#define SOUND_HEAP UINT32_C(0x8c0ffa58)
/* Uncached, once, before Windows CE: no call, no cached store. The kernel
 * image is the one the helper has just checked whole; the words to change are
 * looked at once more, all before the first is written. */
void __attribute__((noinline,used)) kui_vc2_music_install(void);
void kui_vc2_music_install(void) {
    static const uint32_t taps[KUI_VC2_MUSIC_TAPS]={
        0x8c0ac5a0u,0x8c0ac7acu,0x8c0ac8c4u,0x8c0ac9b4u,0x8c0acb3cu,0x8c0acc38u,0x8c0acefcu,0x8c0ad05cu,
        0x8c0ad400u,0x8c0ad49cu,0x8c0ad5f8u,0x8c0ad64cu,0x8c0ad698u,0x8c0ad72cu,0x8c0ad774u,0x8c0ad7bcu,
        0x8c0ad804u,0x8c0ad84cu,0x8c0ad8c0u,0x8c0ada74u,0x8c0addf0u,0x8c0ae1c4u,0x8c0ae26cu};
    const volatile uint32_t *const at=(const volatile uint32_t *)P2(taps);
    const uint32_t hook=(uint32_t)(uintptr_t)kui_armada_ce_maple_hook;
    if(*BODY(KUI_VC2_CE_RAMEND_WORD_P1)!=UINT32_C(KUI_VC2_MUSIC_END_P1) ||
       *BODY(SOUND_HEAP)!=UINT32_C(0x200000) || *BODY(BRIDGE_CALLBACK)!=hook)return;
    for(unsigned i=0u;i<KUI_VC2_MUSIC_TAPS;++i)if(*BODY(at[i])!=UINT32_C(0x8c0010f0))return;
    for(volatile uint32_t *p=(volatile uint32_t *)__vc2_music_bss;p<(volatile uint32_t *)__vc2_music_bss_end;++p)*p=0u;
    for(unsigned i=0u;i<256u;++i) {
        uint32_t crc=i<<8;
        for(unsigned bit=0u;bit<8u;++bit)crc=crc&0x8000u?crc<<1^0x1021u:crc<<1;
        *(volatile uint16_t *)P2(&crc_table[i])=(uint16_t)crc;
    }
    *BODY(KUI_VC2_CE_RAMEND_WORD_P1)=UINT32_C(KUI_VC2_MUSIC_P1);
    *BODY(SOUND_HEAP)=RING;
    *BODY(BRIDGE_CALLBACK)=(uint32_t)(uintptr_t)kui_vc2_music_wrapper;
    for(unsigned i=0u;i<KUI_VC2_MUSIC_TAPS;++i)*BODY(at[i])=(uint32_t)(uintptr_t)kui_vc2_music_tap;
    write32(KUI_VC2_MUSIC_INSTALLED,hook);
}
/* The rest of the file behind this block, and the whole of it checked. */
void __attribute__((used,section(".boot"))) kui_vc2_music_boot(const struct kui_vc2_music_seed *,uint32_t (*)(uint32_t,uint8_t *));
void kui_vc2_music_boot(const struct kui_vc2_music_seed *s,uint32_t (*read)(uint32_t,uint8_t *)) {
    uint8_t *const to=(uint8_t *)(uintptr_t)KUI_VC2_MUSIC_P2;
    /* Nothing the disc's own loader left in the cache may come down later. */
    for(uint32_t at=KUI_VC2_MUSIC_P1;at<KUI_VC2_MUSIC_END_P1;at+=32u)
        __asm__ volatile("ocbi @%0"::"r"(at):"memory");
    for(uint32_t i=1u;i<s->code_bytes/512u;++i)
        if(read(i<s->first_blocks?s->first_lba+i:s->second_lba+i-s->first_blocks,to+512u*i))return;
    uint32_t crc=UINT32_MAX;
    for(uint32_t i=0u;i<s->code_bytes;i+=4u) {
        crc^=*(volatile const uint32_t *)(const void *)(to+i);
        for(unsigned bit=0u;bit<32u;++bit)crc=crc>>1^(crc&1u?UINT32_C(0xedb88320):0u);
    }
    if(~crc==s->file_crc32)((void (*)(void))P2(kui_vc2_music_install))();
}
#else
void music_test_start(void) {
    memset(&M,0,sizeof(M));
    for(unsigned i=0u;i<256u;++i) {
        uint32_t crc=i<<8;
        for(unsigned bit=0u;bit<8u;++bit)crc=crc&0x8000u?crc<<1^0x1021u:crc<<1;
        crc_table[i]=(uint16_t)crc;
    }
}
#endif
