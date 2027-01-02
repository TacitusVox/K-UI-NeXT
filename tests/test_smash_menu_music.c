/* SPDX-License-Identifier: GPL-3.0-only */
/* The production player of Smash Pack's menu music against a modelled card,
 * sound chip and menu (docs/smash-menu-music-spec.md). The chip's clock may
 * run beside TMU0's by some parts in a million; every frame it plays is
 * compared with the track's. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define KUI_SMASH_MENU_MUSIC_HOST_TEST 1
#include "../src/loader/smash_menu_music.c"

static uint8_t sound_ram[0x200000],written_to[0x200000];
static uint32_t channel[64][32];
static bool keyed[64];
static double now,chip_ppm;              /* seconds since the start */
static uint64_t chip_from;static double key_time;
static uint32_t ring_plays;
static unsigned fifo_full,dma_busy,masked;
static bool clock_bad;
static unsigned reads,blocks_read,most_blocks,programmed_reads,refusals,key_ons;
static unsigned card_mode;               /* 0 reads, 1 busy, 2 this read is lost, 3 dead card */
static unsigned calls[5];static uint32_t last_call[4];
static unsigned order_bad;

/* The track: every frame is its own number, scrambled, left and right. */
static uint32_t frame_value(uint32_t n) {return n*UINT32_C(2654435761)^(n>>7);}
static uint32_t tmu(void) {return (uint32_t)(UINT32_C(0xffffffff)-(uint64_t)(now*(44100.0*TICKS/TICK_FRAMES)));}

/* What the chip has played by now, checked against the track. */
static uint64_t heard;static uint32_t music_frames;static uint64_t silent_tail;
static uint32_t expect_at;               /* the track's frame the ring's first frame must be */
static uint64_t wrong;
static void listen(void) {
    if(!keyed[62])return;
    const uint64_t to=(uint64_t)((now-key_time)*44100.0*(1.0+chip_ppm*1e-6));
    while(chip_from<to) {
        const uint32_t at=(uint32_t)(chip_from%FRAMES);
        uint16_t l,r;memcpy(&l,sound_ram+RING+2u*at,2);memcpy(&r,sound_ram+RING+PLANE+2u*at,2);
        const uint32_t got=l|(uint32_t)r<<16,n=expect_at+(uint32_t)chip_from;
        if(n<music_frames) {if(got!=frame_value(n))++wrong;++heard;}
        else {if(got)++wrong;++silent_tail;}
        ++chip_from;
    }
    /* The loop's two frames behind the last repeat the first two. */
}
uint32_t music_test_read(uint32_t at,unsigned width) {
    (void)width;
    if(at==FIFO) {if(fifo_full){if(fifo_full!=UINT32_MAX)--fifo_full;return 0x11u;}return 0u;}
    if(at>=G2_DMA && at<G2_DMA+0x80u)return dma_busy && (at&0x1fu)==0x18u && (at-G2_DMA)/32u==dma_busy-1u;
    if(at==UINT32_C(0xffd8000c))return tmu();
    if(at==UINT32_C(0xffd80008))return UINT32_MAX;
    if(at==UINT32_C(0xffd80010))return 2u;
    if(at==UINT32_C(0xffd80004))return clock_bad?0u:1u;
    if(at==UINT32_C(0xffc00000))return 0x0e0au;
    assert(!"read elsewhere");return 0u;
}
void music_test_write(uint32_t at,uint32_t value) {
    assert(masked && !(at&3u));
    if(at>=SOUND && at<SOUND+sizeof(sound_ram)) {
        const uint32_t to=at-SOUND;
        assert((to>=RING && to<RING+2u*FRAMES+4u) || (to>=RING+PLANE && to<RING+PLANE+2u*FRAMES+4u));
        memcpy(sound_ram+to,&value,4);memset(written_to+to,1,4);return;
    }
    const uint32_t c=(at-UINT32_C(0xa0700000))/0x80u,reg=(at&0x7fu)/4u;
    assert(c==62u || c==63u);
    channel[c][reg]=value;
    if(!reg && (value&KEY_EXECUTE)) {
        listen();
        for(unsigned i=0;i<64;i++) {
            const bool on=(channel[i][0]&KEY_ON)!=0u;
            if(on && !keyed[i]) {
                assert(i>=62u && (channel[i][0]&0x0200u) && channel[i][3]==FRAMES && !channel[i][2]);
                assert(channel[i][1]==0u && (channel[i][0]&0x7fu)==(RING+(i-62u)*PLANE)>>16);
                if(i==62u) {
                    chip_from=0u;key_time=now;++key_ons;++ring_plays;
                }
            }
            keyed[i]=on;
        }
        assert(keyed[62]==keyed[63]);
    }
}
uint32_t music_test_mask(void) {const uint32_t was=masked;masked=1u;return was;}
void music_test_unmask(uint32_t was) {masked=was;}
uint32_t music_test_card(uint32_t lba,uint8_t *out,uint32_t asked) {
    const bool programmed=(asked&KUI_SMASH_MENU_MUSIC_PROGRAMMED)!=0u;
    const uint32_t count=asked&0xffffu;
    assert(masked && (asked&KUI_SMASH_MENU_MUSIC_SOFT) && count && count<=8u);
    assert(!programmed || count<=2u);
    ++reads;programmed_reads+=programmed;if(count>most_blocks)most_blocks=count;
    if(card_mode==1u) {++refusals;return 3u;}
    if(card_mode==3u)return 9u;
    if(card_mode==2u) {card_mode=0u;memset(out,0xee,512);return 9u;}
    /* A piece of the map holds the blocks; out of every piece is an error. */
    uint32_t block=0u;unsigned i;
    for(i=0;i<C.runs;i++) {
        if(lba>=C.run[i].lba && lba+count<=C.run[i].lba+C.run[i].blocks)break;
        block+=C.run[i].blocks;
    }
    assert(i<C.runs);block+=lba-C.run[i].lba;
    uint32_t *to=(uint32_t *)(void *)out;
    for(uint32_t n=0;n<count*128u;n++)to[n]=frame_value(block*128u+n);
    blocks_read+=count;
    return 0u;
}
int music_test_menu(uint32_t which,uint32_t a,uint32_t b,uint32_t c,uint32_t d) {
    const uint32_t name[4]={KUI_SMASH_MENU_VBLANK,KUI_SMASH_MENU_PLAY,KUI_SMASH_MENU_STOP,KUI_SMASH_MENU_UNHOOK};
    unsigned i=0;while(i<4u && name[i]!=which)++i;
    assert(i<4u && !masked);
    ++calls[i];last_call[0]=a;last_call[1]=b;last_call[2]=c;last_call[3]=d;
    /* Whatever ends the music ends it before the menu's own work. */
    if(i && (keyed[62] || M.playing))++order_bad;
    return (int)(100u+i);
}
static void set_up(const uint32_t pieces[][2],unsigned n) {
    memset(sound_ram,0x5a,sizeof(sound_ram));memset(written_to,0,sizeof(written_to));
    memset(channel,0,sizeof(channel));memset(keyed,0,sizeof(keyed));memset(calls,0,sizeof(calls));
    memset(&M,0,sizeof(M));memset(&C.blocks,0,sizeof(C)-offsetof(struct kui_smash_menu_music,blocks));
    now=0;chip_ppm=0;chip_from=0;wrong=heard=silent_tail=0;ring_plays=key_ons=0;
    fifo_full=dma_busy=masked=0;clock_bad=false;order_bad=0;
    reads=blocks_read=most_blocks=programmed_reads=refusals=0;card_mode=0;expect_at=0;
    for(unsigned i=0;i<n;i++){C.run[i].lba=pieces[i][0];C.run[i].blocks=pieces[i][1];C.blocks+=pieces[i][1];}
    C.runs=n;music_frames=C.blocks*128u;
}
/* One vertical blank. When the ring has begun again, the player's own count
 * says which frame stands first; that count is what the chip is held to. */
static void blank(void) {
    now+=1.0/59.94;listen();
    const unsigned before=key_ons;
    assert(kui_smash_menu_music_vblank(7)==100 && !masked);
    if(key_ons!=before)expect_at=(M.block*128u)-M.written;
}
static void play(void) {
    assert(kui_smash_menu_music_play(39u,39u,79u,0u)==101);
    assert(last_call[0]==39u && last_call[1]==39u && last_call[2]==79u && !last_call[3]);
}
static const uint32_t ONE[][2]={{5000u,96702u}},THREE[][2]={{5000u,4001u},{90000u,3u},{20000u,92698u}};

static void whole_track(const uint32_t pieces[][2],unsigned n,double ppm) {
    set_up(pieces,n);chip_ppm=ppm;
    for(unsigned i=0;i<100u;i++)blank();
    assert(!reads && !key_ons && calls[0]==100u);   /* nothing before the menu asks */
    play();
    const double started=now;
    unsigned first=0;while(!key_ons){blank();++first;}
    assert(first<=9u && expect_at==0u);              /* sounding within 0.15 s */
    while(key_ons<3u && now-started<1000.0)blank();
    const double lap=(now-started)/2.0;
    if(key_ons!=3u || wrong || expect_at)printf("ppm %.0f: key-ons %u, wrong %llu, heard %llu of %u, next %u, block %u\n",ppm,key_ons,(unsigned long long)wrong,(unsigned long long)heard,music_frames,expect_at,M.block);
    assert(key_ons==3u && !wrong && !order_bad && expect_at==0u);
    assert(heard==2u*(uint64_t)music_frames);        /* both laps, every frame */
    assert(lap>280.6 && lap<281.5 && most_blocks==8u && !programmed_reads);
    printf("  %u pieces, chip %+.0f ppm: two laps of %.2f s, %llu frames right, %u blocks a read at most\n",
        n,ppm,lap,(unsigned long long)heard,most_blocks);
}
int main(void) {
    setvbuf(stdout,NULL,_IONBF,0);
    for(int ppm=-180;ppm<=180;ppm+=60)whole_track(ONE,1u,ppm);
    whole_track(THREE,3u,0);
    /* The two repeated frames and nothing else outside the planes. */
    assert(!memcmp(sound_ram+RING,sound_ram+RING+2u*FRAMES,4u));
    for(uint32_t i=0;i<sizeof(sound_ram);i++)
        assert(written_to[i]==((i>=RING && i<RING+2u*FRAMES+4u) || (i>=RING+PLANE && i<RING+PLANE+2u*FRAMES+4u)));

    /* The menu reads a file for a second: no gap; for three: the music
     * stops and goes on where it stood. */
    set_up(ONE,1u);play();for(unsigned i=0;i<600u;i++)blank();
    assert(key_ons==1u);card_mode=1u;for(unsigned i=0;i<60u;i++)blank();
    card_mode=0u;for(unsigned i=0;i<600u;i++)blank();
    assert(key_ons==1u && !wrong && refusals==60u && programmed_reads==60u);
    const uint64_t before=heard;card_mode=1u;for(unsigned i=0;i<180u;i++)blank();
    assert(!keyed[62] && !wrong);
    card_mode=0u;for(unsigned i=0;i<300u;i++)blank();
    assert(key_ons==2u && !wrong && expect_at && heard>before);

    /* One block lost: again by programmed transfers, no gap. */
    set_up(ONE,1u);play();
    for(unsigned i=0;i<3000u;i++){if(i%10u==5u)card_mode=2u;blank();}
    assert(key_ons==1u && !wrong && programmed_reads>=290u && programmed_reads<=301u);

    /* A dead card: silence, and the menu goes on. */
    set_up(ONE,1u);play();for(unsigned i=0;i<100u;i++)blank();
    card_mode=3u;for(unsigned i=0;i<300u;i++)blank();
    assert(!keyed[62] && !wrong && calls[0]==400u && M.playing);

    /* Stop, leave, play anew: silence first, then the menu's own call. */
    set_up(ONE,1u);play();for(unsigned i=0;i<100u;i++)blank();
    assert(keyed[62] && kui_smash_menu_music_stop()==102 && !keyed[62] && calls[2]==1u);
    unsigned was=reads;for(unsigned i=0;i<100u;i++)blank();
    assert(reads==was);
    play();for(unsigned i=0;i<100u;i++)blank();
    assert(keyed[62] && !expect_at && !wrong);
    assert(kui_smash_menu_music_unhook(0x8c010120u)==103 && last_call[0]==0x8c010120u && !keyed[62]);
    was=reads;for(unsigned i=0;i<100u;i++)blank();
    assert(reads==was && !order_bad);

    /* Another track, or no pieces: the menu's own calls only. */
    set_up(ONE,1u);assert(kui_smash_menu_music_play(5u,5u,0u,0u)==101);
    for(unsigned i=0;i<100u;i++)blank();
    assert(!reads && !key_ons);
    set_up(ONE,0u);play();for(unsigned i=0;i<100u;i++)blank();
    assert(!reads && !key_ons);

    /* A sound transfer of the menu's under way: that vertical blank waits. */
    for(unsigned c=1;c<=4u;c++) {
        set_up(ONE,1u);play();dma_busy=c;for(unsigned i=0;i<30u;i++)blank();
        assert(!reads && !key_ons);dma_busy=0u;for(unsigned i=0;i<30u;i++)blank();
        assert(key_ons==1u);
    }
    /* A full bus for a while is waited out; for ever ends the music only. */
    set_up(ONE,1u);play();
    for(unsigned i=0;i<300u;i++){fifo_full=100u;blank();}
    assert(key_ons==1u && !wrong);
    fifo_full=UINT32_MAX;for(unsigned i=0;i<10u;i++)blank();
    assert(!M.playing && !M.keyed && calls[0]==310u);
    /* No clock to go by: no music. */
    set_up(ONE,1u);clock_bad=true;play();for(unsigned i=0;i<30u;i++)blank();
    assert(!reads && !key_ons && !M.playing);
    puts("Smash menu music player: OK");
    return 0;
}
