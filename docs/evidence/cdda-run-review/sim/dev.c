#include "cpu.h"
#include "dev.h"
#include "sim.h"
u64 dev_next=~0ull; bool dev_irq_check;
struct dev d;
struct card card;
struct opts o;
static u32 rng_state=1;
u32 rnd(void){rng_state^=rng_state<<13;rng_state^=rng_state>>17;rng_state^=rng_state<<5;return rng_state;}
u32 rndn(u32 n){return n?rnd()%n:0;}
void rnd_seed(u32 s){rng_state=s*2654435761u^0x9e3779b9u;if(!rng_state)rng_state=1;for(int i=0;i<8;i++)rnd();}
static u8 rev8(u8 x){x=(u8)((x>>4)|(x<<4));x=(u8)(((x&0xcc)>>2)|((x&0x33)<<2));return (u8)(((x&0xaa)>>1)|((x&0x55)<<1));}
static u16 crc16b(const u8*p,unsigned n){u16 crc=0;for(unsigned i=0;i<n;i++){crc^=(u16)(p[i]<<8);for(int b=0;b<8;b++)crc=(u16)(crc&0x8000?(crc<<1)^0x1021:crc<<1);}return crc;}
/* ---- card ---- */
static void enq(u8 v){if(card.qlen>=sizeof card.queue)die("card queue full");card.queue[(card.qhead+card.qlen++)%sizeof card.queue]=v;}
static u32 next_gap(void){ if(o.gap_long&&!rndn(o.gap_long_every)){++card.long_gaps;return o.gap_long;} return 1u+rndn(o.gap_max+1u); }
static void block_load(void){ card_block(card.lba,card.block); card.crc=crc16b(card.block,512);
    card.bad=false; if(o.corrupt_every&&!rndn(o.corrupt_every))card.bad=true; if(card.lba==o.corrupt_lba&&o.corrupt_count){--o.corrupt_count;card.bad=true;}
    if(card.lba==o.corrupt_always)card.bad=true; }
static u8 stream_byte(void){
    u32 f=card.frame++;
    if(card.dead)return 0xff;
    if(f<card.gap)return 0xff;
    if(f==card.gap){block_load();if(card.lba==o.bad_token_lba&&o.bad_token_count){--o.bad_token_count;return 0x05;}return 0xfe;}
    if(f<=card.gap+512u){u8 v=card.block[f-card.gap-1u];if(card.bad&&f-card.gap-1u==77u)v^=0x10;return v;}
    if(f==card.gap+513u)return (u8)(card.crc>>8);
    ++card.lba;card.frame=0;card.gap=next_gap();++card.blocks_sent;
    if(o.dead_after&&!--o.dead_after)card.dead=true;
    return (u8)card.crc;
}
static void card_command(void){
    unsigned index=card.cmd[0]&63u;u32 arg=(u32)card.cmd[1]<<24|(u32)card.cmd[2]<<16|(u32)card.cmd[3]<<8|card.cmd[4];
    if(card.dead&&o.dead_mute)return;
    if(index==12){++card.cmd12;if(!card.streaming&&!card.start_after){enq(0xff);enq(0x04);return;}
        card.streaming=card.start_after=false;card.qlen=0;enq(0x3c);enq(0x00);for(u32 i=0,n=o.busy?rndn(o.busy+1):0;i<n;i++)enq(0x00);return;}
    if(index==18){++card.cmd18;if(card.streaming||card.start_after){++card.protocol_errors;}
        enq(0xff);if(arg>=card.blocks){enq(0x40);return;}enq(0x00);card.lba=arg;card.frame=0;card.gap=o.first_gap?1u+rndn(o.first_gap):next_gap();card.start_after=true;return;}
    if(index==13){enq(0xff);enq(0);enq(0);return;}
    if(index==17){enq(0xff);enq(0x05);return;}
    ++card.protocol_errors; enq(0xff);enq(0x04);
}
static u8 card_clock(u8 mosi){
    u8 out;++card.clocks;
    if(card.qlen){out=card.queue[card.qhead];card.qhead=(card.qhead+1u)%sizeof card.queue;--card.qlen;}
    else if(card.start_after){card.start_after=false;card.streaming=true;out=stream_byte();}
    else if(card.streaming)out=stream_byte();
    else out=0xff;
    if(card.cmd_len||(mosi&0xc0u)==0x40u){card.cmd[card.cmd_len++]=mosi;if(card.cmd_len==6){card.cmd_len=0;card_command();}}
    return out;
}
/* ---- SCI + channel 1 ---- */
static bool cs_low(void){return (d.pctra&0xc000u)==0x4000u&&!(d.pdtra&0x80u);}
static bool dma_on(void){return (d.chcr&1u)&&!(d.chcr&2u)&&(d.dmaor&7u)==1u&&((d.chcr>>8)&15u)==9u;}
static u32 tscale(int i){static const u32 k[8]={16,64,256,1024,4096,16,16,16};return k[d.tcrr[i]&7u];}
static u64 tunder(int i){ /* the cycle of the next underflow */ if(!(d.tstr&(1u<<i)))return ~0ull; return d.tbase[i]+((u64)d.tcnt[i]+1u)*tscale(i); }
static u32 tcnt(int i){ if(!(d.tstr&(1u<<i)))return d.tcnt[i]; u64 t=(now-d.tbase[i])/tscale(i); return t<=d.tcnt[i]?d.tcnt[i]-(u32)t:0u; }
static void tsync(int i){u32 v=tcnt(i);u64 k=tscale(i);if(d.tstr&(1u<<i))d.tbase[i]+=(now-d.tbase[i])/k*k;else d.tbase[i]=now;d.tcnt[i]=v;}
static void tfire(int i){ u64 at=tunder(i); d.tbase[i]=at; d.tcnt[i]=d.tcor[i]; d.tcrr[i]|=0x100u; ++d.underflows[i]; }
static u64 bit8(void){return 128ull*(d.brr+1u);}
static void resched(void){u64 t=~0ull;if(d.shifting&&d.shift_end<t)t=d.shift_end;if(d.rxrun&&d.rx_end<t)t=d.rx_end;if(d.dma_pending&&d.dma_at<t)t=d.dma_at;if(d.vbl_on&&d.vbl_at<t)t=d.vbl_at;for(int i=0;i<3;i++){u64 w=tunder(i);if(w<t)t=w;}dev_next=t;dev_irq_check=true;}
static void set_rdrf(u8 rdr){d.rdr=rdr;d.ssr|=0x40;if((d.scr&0x40u)&&dma_on()){d.dma_pending=true;d.dma_at=now+30+rndn(o.dma_lat+1u);if(d.hold_until>d.dma_at)d.dma_at=d.hold_until;}}
void dma_store(void){
    /* channel 1 takes RDR */
    if(!dma_on()){d.dma_pending=false;return;}
    u32 a=d.dar&0x1fffffffu;
    if((d.sar&0x1fffffffu)!=0x1fe00014u){ /* a foreign use with the SCI's request: moves something else */ d.dma_pending=false; return; }
    dma_write_check(a,d.rdr);
    ram[a&0xffffffu]=d.rdr; ++d.dma_bytes;
    d.ssr&=(u8)~0x40u; if((d.chcr&0xc000u)==0x4000u)++d.dar; --d.tcr; d.tcr&=0xffffffu; if(!d.tcr)d.chcr|=2u;
    d.dma_pending=false;
}
void dev_run(void){
    for(;;){
        u64 t=~0ull;int k=0;
        if(d.dma_pending&&d.dma_at<t){t=d.dma_at;k=1;}
        if(d.shifting&&d.shift_end<t){t=d.shift_end;k=2;}
        if(d.rxrun&&d.rx_end<t){t=d.rx_end;k=3;}
        if(d.vbl_on&&d.vbl_at<t){t=d.vbl_at;k=4;}
        for(int i=0;i<3;i++){u64 w=tunder(i);if(w<t){t=w;k=5+i;}}
        if(t>now||!k)break;
        u64 keep=now; now=t;
        if(k==1)dma_store();
        else if(k==2){
            d.shifting=false;u8 mosi=(d.scmr&8u)?d.tsr:rev8(d.tsr);u8 miso=cs_low()?card_clock(mosi):0xff;++d.programmed;
            if(d.scr&0x10u){if(d.ssr&0x40u)d.ssr|=0x20u;else set_rdrf((d.scmr&8u)?miso:rev8(miso));}
            if(d.tdr_full){d.tdr_full=false;d.tsr=d.tdr;d.shifting=true;d.shift_end=now+bit8();d.ssr|=0x80u;}else if(d.ssr&0x80u)d.ssr|=4u;
        } else if(k==3){
            u8 miso=cs_low()?card_clock(0xff):0xff;++d.rx_bytes;
            if(o.lose_every&&!rndn(o.lose_every)&&d.dma_pending==false){d.hold_until=now+300;++d.lost;}
            if(d.ssr&0x40u){d.ssr|=0x20u;d.rxrun=false;++d.overruns;}
            else {set_rdrf((d.scmr&8u)?miso:rev8(miso));d.rx_end=now+bit8();}
        } else if(k==4){d.vbl_at+=3333333ull;++d.frames;}
        else if(k>=5)tfire(k-5);
        now=keep;
    }
    resched();
}
static void module_off(void){d.scr=0;d.smr=0;d.brr=0xff;d.scmr=0;d.ssr=0x84;d.rdr=0;d.shifting=d.rxrun=d.tdr_full=d.dma_pending=false;}
static bool erireq(void){return !(d.stbcr&1u)&&(d.scr&0x40u)&&(d.ssr&0x38u);}
static bool rxireq(void){return !(d.stbcr&1u)&&(d.scr&0x40u)&&(d.ssr&0x40u)&&!(d.sptr&0x80u)&&!dma_on();}
static u32 irq_best(u32*lvl){ u32 best=0,ev=0; u32 l=(d.iprb>>4)&15u; if((erireq()||rxireq())&&l>best){best=l;ev=erireq()?0x4e0u:0x500u;}
    for(int i=0;i<3;i++)if((d.tcrr[i]&0x120u)==0x120u){l=(u32)(d.ipra>>(12-4*i))&15u;if(l>best){best=l;ev=0x400u+0x20u*(u32)i;}}
    *lvl=best; return ev; }
bool dev_irq_pending(void){ if(c.sr&SR_BL)return false; u32 l; if(!irq_best(&l))return false; return l>((c.sr>>4)&15u); }
void dev_take_irq(void){ u32 l; u32 ev=irq_best(&l); if(ev<0x4e0u)++d.timer_irqs; sim_irq(ev,l); }
u32 dev_read(u32 a,int n){
    now+=12; if(now>=dev_next)dev_run();
    switch(a){
    case 0xffe00000u:return d.stbcr&1u?0:d.smr; case 0xffe00004u:return d.stbcr&1u?0xff:d.brr; case 0xffe00008u:return d.stbcr&1u?0:d.scr; case 0xffe0000cu:return d.tdr;
    case 0xffe00010u:return d.stbcr&1u?0x84:d.ssr; case 0xffe00014u:return d.rdr; case 0xffe00018u:return d.stbcr&1u?0:d.scmr; case 0xffe0001cu:return d.sptr;
    case 0xffc00004u:return d.stbcr; case 0xffc00000u:return 0x0e0au;
    case 0xff80002cu:return d.pctra; case 0xff800030u:return d.pdtra;
    case 0xffa00010u:return d.sar; case 0xffa00014u:return d.dar; case 0xffa00018u:return d.tcr; case 0xffa0001cu:return d.chcr; case 0xffa00040u:return d.dmaor;
    case 0xffa00020u:case 0xffa00024u:case 0xffa00028u:case 0xffa0002cu:case 0xffa00030u:case 0xffa00034u:case 0xffa00038u:case 0xffa0003cu:return 0;
    case 0xffd00004u:return d.ipra; case 0xffd00008u:return d.iprb; case 0xffd0000cu:return d.iprc; case 0xffd00000u:return 0;
    case 0xffd80004u:return d.tstr;
    case 0xffd80008u:return d.tcor[0]; case 0xffd8000cu:return tcnt(0); case 0xffd80010u:return d.tcrr[0];
    case 0xffd80014u:return d.tcor[1]; case 0xffd80018u:return tcnt(1); case 0xffd8001cu:return d.tcrr[1];
    case 0xffd80020u:return d.tcor[2]; case 0xffd80024u:return tcnt(2); case 0xffd80028u:return d.tcrr[2];
    case 0xff00001cu:return 0x105u; case 0xff000010u:return 0; case 0xff000028u:return d.intevt; case 0xff000024u:return 0;
    }
    die("read of register %08x (%d) at pc %08x",a,n,c.pc);
}
void dev_write(u32 a,u32 v,int n){
    now+=8; if(now>=dev_next)dev_run(); (void)n;
    bool off=d.stbcr&1u;
    switch(a){
    case 0xffe00000u:if(!off)d.smr=(u8)v;break; case 0xffe00004u:if(!off)d.brr=(u8)v;break;
    case 0xffe00008u:{ if(off)break; u8 old=d.scr;d.scr=(u8)v;
        if(old&~v&0x20u){d.shifting=d.tdr_full=false;d.ssr|=0x84u;}
        if(!(v&0x20u))d.ssr|=0x84u;
        if((old&0x10u)&&!(v&0x10u)){ if(d.rxrun){++d.cut_midbyte; if(!cs_low())--d.cut_midbyte; } d.rxrun=false; d.dma_pending=false;}
        if((v&0x30u)==0x10u&&!d.rxrun&&!(d.ssr&0x38u)&&(old&0x30u)!=0x10u){d.rxrun=true;d.rx_end=now+bit8()+40;++d.rx_starts;if(d.brr||d.smr!=0x80u)++d.odd_format;}
        break;}
    case 0xffe0000cu:d.tdr=(u8)v;break;
    case 0xffe00010u:{ if(off)break; u8 s=d.ssr;u8 cleared=(u8)(s&~v&0xf8u); d.ssr=(u8)(s&~cleared);
        if(cleared&0x40u)d.dma_pending=false;
        if((cleared&0x80u)&&(d.scr&0x20u)){ d.ssr&=(u8)~4u; if(!d.shifting){d.tsr=d.tdr;d.shifting=true;d.shift_end=now+bit8();d.ssr|=0x80u;}else d.tdr_full=true; }
        if((cleared&0x38u)&&(d.scr&0x30u)==0x10u&&!(d.ssr&0x38u)&&!d.rxrun){d.rxrun=true;d.rx_end=now+bit8();}
        break;}
    case 0xffe00018u:if(!off)d.scmr=(u8)v;break; case 0xffe0001cu:d.sptr=(u8)v;break;
    case 0xffc00004u:if((v&1u)&&!(d.stbcr&1u)){module_off();++d.module_resets;}d.stbcr=(u8)v;break;
    case 0xff80002cu:d.pctra=v;break; case 0xff800030u:d.pdtra=(u16)v;break;
    case 0xffa00010u:d.sar=v;break; case 0xffa00014u:d.dar=v;break; case 0xffa00018u:d.tcr=v&0xffffffu;break;
    case 0xffa0001cu:{u32 te=d.chcr&2u;d.chcr=(v&~2u)|(te&v);if(!dma_on())d.dma_pending=false;else if((d.ssr&0x40u)&&(d.scr&0x40u)&&!d.dma_pending){d.dma_pending=true;d.dma_at=now+30;}break;}
    case 0xffa00040u:d.dmaor=v;break;
    case 0xffd00004u:d.ipra=(u16)v;break; case 0xffd00008u:d.iprb=(u16)v;++d.iprb_writes;break; case 0xffd0000cu:d.iprc=(u16)v;break;
    case 0xffd80004u:for(int i=0;i<3;i++)tsync(i);d.tstr=(u8)v;break;
    case 0xffd80014u:d.tcor[1]=v;break; case 0xffd80018u:tsync(1);d.tcnt[1]=v;d.tbase[1]=now;break; case 0xffd8001cu:tsync(1);d.tcrr[1]=(u16)((v&~0x100u)|(v&d.tcrr[1]&0x100u));break;
    case 0xffd80020u:d.tcor[2]=v;break; case 0xffd80024u:tsync(2);d.tcnt[2]=v;d.tbase[2]=now;break; case 0xffd80028u:tsync(2);d.tcrr[2]=(u16)((v&~0x100u)|(v&d.tcrr[2]&0x100u));break;
    default:die("write of register %08x=%08x (%d) at pc %08x",a,v,n,c.pc);
    }
    resched();
}
u32 ext_read(u32 p,int n){ now+=60; if(now>=dev_next)dev_run(); if(p==0x005f810cu)return (u32)((now/12700u)%525u); (void)n; return ext_mem(p,n,0,false); }
void ext_write(u32 p,u32 v,int n){ now+=20; if(now>=dev_next)dev_run(); ext_mem(p,n,v,true); }
void dev_reset(void){ memset(&d,0,sizeof d); d.brr=0xff;d.ssr=0x84;d.stbcr=0;d.pdtra=0x80;d.pctra=0;d.dmaor=0x8201;d.tstr=1;for(int i=0;i<3;i++){d.tcor[i]=d.tcnt[i]=0xffffffffu;d.tbase[i]=now;}d.tcrr[0]=2;d.iprb=0;d.sptr=0;
    d.sar=0x0c123450;d.dar=0x0c223450;d.tcr=0x40;d.chcr=0x12c0;d.vbl_on=true;d.vbl_at=now+3333333ull; memset(&card,0,sizeof card);card.blocks=60000000u; resched(); }
void dev_touch(void){resched();}
void dma_kick(void){ /* the channel was re-programmed by the test */ if((d.ssr&0x40u)&&(d.scr&0x40u)&&dma_on()&&!d.dma_pending){d.dma_pending=true;d.dma_at=now+30;} if(!dma_on())d.dma_pending=false; resched(); }
void sci_stop_mstp(void){module_off();d.stbcr|=1u;resched();}
void sci_scr0(void){d.scr=0;d.rxrun=d.shifting=d.dma_pending=false;d.ssr|=0x84;resched();}
