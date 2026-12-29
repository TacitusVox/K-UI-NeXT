/* SPDX-License-Identifier: GPL-3.0-only */
/* t_music.c of the run review with its reads replaced: whole sound banks beside a playing audio track,
 * as one request each (mode "") or a sector at a time through a stack buffer (mode "o"). */
#include "harness.h"
/* t_music DIR SEED0 SEEDS SECONDS MODE: an audio track wanted at every frame's heartbeat beside the game's reads */
#define MAIL WORKERU(W_kui_toy_cdda_mail)
#define M_WANT_GEN (MAIL+4)
#define M_WANT_TRACK (MAIL+8)
#define M_WANT_LBA (MAIL+12)
#define M_WANT_END (MAIL+16)
#define M_FLAGS (MAIL+20)
#define M_HAVE (MAIL+24)
#define M_CARD (MAIL+28)
#define M_SINKOFF (MAIL+36)
#define M_SINKBYTES (MAIL+40)
#define M_SINK (MAIL+1312-1024)
static u32 pk(u32 a){u32 p=a&0xffffffu;return (u32)ram[p]|(u32)ram[p+1]<<8|(u32)ram[p+2]<<16|(u32)ram[p+3]<<24;}
static void po(u32 a,u32 v){u32 p=a&0xffffffu;for(int i=0;i<4;i++)ram[p+(u32)i]=(u8)(v>>8*i);}
extern u32 disc_seed; static u32 mix2(u32 x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;x^=x>>16;return x;}
static u8 audio_byte(u32 lba,u32 i){return (u8)(mix2(lba*7919u+(i>>2))>>8*(i&3u));}
static u32 gen=1,lba0=65000,lba1=68000; static u64 taken,audio_bad; static double ring; static u64 ring_at,dry_ms; static u32 dry,hb,hb_visits; static u64 worst_hb;
static void music_reset(void){gen=1;taken=0;audio_bad=0;ring=0;ring_at=now;dry=0;dry_ms=0;hb=hb_visits=0;worst_hb=0;}
static void heartbeat(void){ /* the worker's, IMASK 15, at a frame's Maple completion */
    double used=(double)(now-ring_at)/200e6*176400.0;ring_at=now; if(ring<used){if(taken){++dry;dry_ms+=(u64)((used-ring)/176.4);}ring=0;}else ring-=used;
    ++hb; po(MAIL,0x4b43444du);po(M_WANT_GEN,gen);po(M_WANT_TRACK,4);po(M_WANT_LBA,lba0);po(M_WANT_END,lba1); u64 t=now;
    for(int v=0;v<12;v++){ u32 room=(u32)(65536.0-ring)/512u; if(!room)break; if(room>2)room=2; po(M_FLAGS,room|1u<<8|(ring<21845.0?1u:0u)<<16);
        struct cpu s=c; c.sr=SR_MD|0xf0u; extern bool in_reader_code; in_reader_code=true; call_sh(A_kui_native_readahead_aux_visit,2u,0u,REGION,0,LEASE+0x11000u-64u); in_reader_code=false; c=s; ++hb_visits;
        if(pk(M_HAVE)!=gen)break; u32 n=pk(M_SINKBYTES),off=pk(M_SINKOFF); if(!n)break; if(n>1024)die("sink %u",n);
        for(u32 i=0;i<n;i++){u32 at=off+i;if(ram[(M_SINK&0xffffffu)+i]!=audio_byte(lba0+at/2352u,at%2352u))++audio_bad;}
        if(off!=(u32)taken)die("audio offset %u want %llu",off,(unsigned long long)taken);
        taken+=n;ring+=n;po(M_SINKOFF,off+n);po(M_SINKBYTES,0); if(pk(M_CARD)!=2u||(now-t)>600000u)break; }
    if(now-t>worst_hb)worst_hb=now-t; }
static u64 next_hb;
static void idle_frames(u64 cycles){u64 end=now+cycles;while(now<end){u64 stop=next_hb<end?next_hb:end;if(stop>now)game_idle(stop-now);if(now>=next_hb){heartbeat();next_hb+=3333333ull;}}}
int main(int argc,char**argv){ extern const char*build_dir; build_dir=argv[1]; static u32 s; u32 s0=(u32)atoi(argv[2]),seeds=(u32)atoi(argv[3]); double secs=atof(argv[4]); const char*mode=argc>5?argv[5]:""; static u32 fails;
    for(s=s0;s<s0+seeds;s++){ static u32 reads,aborts; reads=aborts=0; static double rd_ms; rd_ms=0; static u64 bytes; bytes=0; static double worst_read; worst_read=0;
        if(setjmp(stop_env)){printf("SEED %u: STOP %d %s (stream %u run %u active %u) at %.1f ms\n",s,stop_code,stop_text,E(T_STATE),run_state().state,E(E_ACTIVE),(double)now/200000.0);++fails;continue;}
        boot(s); music_reset(); next_hb=now+3333333ull; gd(3,0,0); u32 im=strchr(mode,'M')?15u:0u; game_sr=SR_MD|im<<4; if(strchr(mode,'l'))o.lose_every=300000; if(strchr(mode,'c'))o.corrupt_every=1500; o.first_gap=600;
        idle_frames(60000000ull); double pause=strchr(mode,'d')?30.0:400.0; u32 maxc=strchr(mode,'s')?12u:90u;
        static const u32 banks[]={118,110,30,142,18,96,474}; u32 way=strchr(mode,'o')?1u:0u; unsigned bi=0; (void)maxc; (void)pause;
        while((double)now/200e6<secs){ /* one bank, whole, as one request or a sector at a time through a stack buffer */
            u32 n=banks[bi++%7u],lba=45000u+rndn(14000); u64 t0=now; ++reads;
            for(u32 k=0;k<(way?n:1u);k++){ u32 cnt=way?1u:n; s32 t=gd_request(17u,lba+k,cnt,way?0x8c00eb00u:0x8c600000u); if(t<=0)die("refused"); s32 st; u32 polls=0;
                for(;;){idle_frames(4000);gd(2,0,0);st=gd_check((u32)t);if(st!=1)break; if(++polls>600000)die("no progress");}
                if(st!=2)die("failed %d",st); if(check_data())die("data"); q.live=false; if(way)idle_frames(60000); }
            double ms=(double)(now-t0)/200000.0; rd_ms+=ms;bytes+=n*2048u;if(ms>worst_read)worst_read=ms; if(run_state().state)die("run left");
            idle_frames(40000000ull); }
        struct trun u=run_state();
        printf("seed %u: %.1f s, reads %u (%u aborted) %.2f MB/s worst read %.0f ms | audio %.1f KB/s, dry %u times (%llu ms), wrong bytes %llu, heartbeat visits %u worst %.2f ms | runs %u short %u blocks %u | bad dma %u cpu %u, call %.1f irq %.1f ms\n",s,(double)now/200e6,reads,aborts,rd_ms>0?(double)bytes/1000.0/rd_ms:0,worst_read,(double)taken/1000.0/((double)now/200e6),dry,(unsigned long long)dry_ms,(unsigned long long)audio_bad,hb_visits,(double)worst_hb/200000.0,u.arms,u.shorts,u.blocks,n_.dma_bad,n_.cpu_bad,(double)n_.worst_call/200000.0,(double)n_.worst_irq/200000.0); if(audio_bad||n_.dma_bad||n_.cpu_bad)++fails; }
    printf("fails %u\n",fails); return fails!=0; }
