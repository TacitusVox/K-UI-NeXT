#include "harness.h"
#include "dev.h"
u32 irq_trace_us; u32 game_sr=SR_MD; struct req q; struct counts n_;
bool pc_is_watched[1u<<13];
static void watch(u32 pc){pc_is_watched[(pc>>5)&0x1fffu]=true;}
/* ---- disc ---- */
struct ext { u32 file_block,card,blocks; int track; };
static struct ext exts[160]; static unsigned next_;
struct trk { u32 start,end; bool audio; unsigned first,count; };
struct trk tracks[8]; unsigned ntracks;
u32 disc_seed;
static u32 edc_table[256];
static void edc_init(void){for(u32 i=0;i<256;i++){u32 e=i;for(int b=0;b<8;b++)e=(e>>1)^((e&1)?0xD8018001u:0);edc_table[i]=e;}}
static u32 mix(u32 x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;x^=x>>16;return x;}
u8 user_byte(u32 lba,u32 i){u32 k=mix(lba*2654435761u^disc_seed);unsigned m=k&15u;if(m==0)return 0xff;if(m==1)return 0xfe;if(m==2)return (i%517u)==3u?0xfe:0xff;if(m==3)return 0;u32 w=mix(k^(i>>2));return (u8)(w>>8*(i&3u));}
static u8 bcd(u32 v){return (u8)(v/10u*16u+v%10u);}
static struct {u32 lba;bool ok;u8 b[2352];} scache[64];
static const u8 *sector(u32 lba,bool audio){
    unsigned s=lba&63u;if(scache[s].ok&&scache[s].lba==lba)return scache[s].b;
    u8*b=scache[s].b;scache[s].ok=true;scache[s].lba=lba;
    if(audio){for(u32 i=0;i<2352;i++)b[i]=(u8)(mix(lba*7919u+(i>>2))>>8*(i&3u));return b;}
    memset(b,0,2352);b[0]=0;memset(b+1,0xff,10);b[11]=0;u32 f=lba+150u;b[12]=bcd(f/75u/60u);b[13]=bcd(f/75u%60u);b[14]=bcd(f%75u);b[15]=1;
    for(u32 i=0;i<2048;i++)b[16+i]=user_byte(lba,i);
    u32 e=0;for(u32 i=0;i<2064;i++)e=(e>>8)^edc_table[(e^b[i])&255u];for(int i=0;i<4;i++)b[2064+i]=(u8)(e>>8*i);
    return b;}
void card_block(u32 lba,u8 out[512]){
    for(unsigned i=0;i<next_;i++)if(lba-exts[i].card<exts[i].blocks){const struct trk*t=&tracks[exts[i].track];u64 off=((u64)exts[i].file_block+(lba-exts[i].card))*512u;
        for(u32 k=0;k<512;k++){u64 p=off+k;u32 s=t->start+(u32)(p/2352u);out[k]=s<t->end?sector(s,t->audio)[p%2352u]:0xEE;}return;}
    for(u32 k=0;k<512;k++)out[k]=(u8)(mix(lba)>>8*(k&3));
}
/* ---- memory rules ---- */
static bool in_reader(u32 p){return (p>=0x0c40dfe0u&&p<0x0c455000u)||(p>=0x0c004000u&&p<0x0c008000u);}
static bool in_req(u32 p){u32 b=q.dest&0x1fffffffu;return q.live&&p>=b&&p-b<q.bytes;}
extern bool in_reader_code; bool in_reader_code;
static u32 bad_first,bad_pc;
void dma_write_check(u32 p,u8 v){(void)v;
    bool ok=(p>=((REGION+0x20u)&0x1fffffffu)&&p<((REGION+0x240u)&0x1fffffffu))||(p>=((REGION+0x540u)&0x1fffffffu)&&p<((REGION+0x760u)&0x1fffffffu))||(p>=0x0c428000u&&p<0x0c455000u)||in_req(p);
    if(!ok){if(!n_.dma_bad++){bad_first=p;bad_pc=c.pc;}}
    if(ok&&in_req(p)&&cached_dirty(p)){++n_.cpu_bad;if(n_.cpu_bad==1)fprintf(stderr,"dirty line under DMA at %08x\n",p);}
}
extern void (*watch_write)(u32 phys,u32 v,int n);
static void ww(u32 p,u32 v,int nn){(void)v;
    if(!in_reader_code)return;
    if(in_reader(p)||in_req(p)||(p>=0x0c010000u&&p<0x0c012000u)||p>=0x0cf00000u||(p>=0x0c000000u&&p<0x0c010000u))return;
    if(!n_.cpu_bad++)fprintf(stderr,"stray CPU write %d at %08x pc %08x\n",nn,p,c.pc);
}
u32 ext_mem(u32 p,int n,u32 v,bool write){(void)p;(void)n;(void)v;(void)write;return 0;}
/* ---- calls ---- */
extern bool dev_irq_check;
u32 last_event_calls;
bool pc_event(u32 pc){
    if(pc==DEFAULT_CB){++n_.default_cb;return false;}
    if(pc==R_kui_vmu_observe_low_failure){stop_code=1;snprintf(stop_text,sizeof stop_text,"FAULT PAGE (low_failure) pr %08x",c.pr);longjmp(stop_env,1);}
    return false;
}
int irq_sr_mode; /* how the game's dispatcher runs callbacks: 0 level, 1 IMASK15 */
static unsigned irq_depth;
u32 storm_run;
void sim_irq(u32 event,u32 level){
    struct cpu s=c; bool rc=in_reader_code; u64 t=now; ++n_.irqs; d.intevt=event;
    if(irq_depth)die("nested interrupt");
    ++irq_depth;
    u32 before=(d.scr&0x40u)&&(d.ssr&0x78u);
    now+=60; /* the game's own entry */
    c.sr=SR_MD|((irq_sr_mode?15u:level)<<4);
    u32 cb=peek32(GAME_VBR+0x25cu-(0x4e0u>>3)+(event>>3));
    in_reader_code=true;
    struct trun b4=run_state(); u32 ib=E(E_IRQBLOCKS),cb0=E(E_CALLBLOCKS),pos=E(E_CDONE),st0=E(T_STATE),bl0=E(T_BLOCKS),cy=card.blocks_sent;
    call_sh(cb,event,0,0,0,IRQ_STACK);
    now+=60;
    if(irq_trace_us&&now-t>200ull*irq_trace_us){struct trun a=run_state(); fprintf(stderr,"IRQ %x %.0f us at %.3f ms: run state %u->%u have %u->%u parsed %u->%u arms %u->%u | irq blocks +%u call +%u done %u->%u of %u | stream %u->%u blocks +%u card sent +%u\n",event,(double)(now-t)/200.0,(double)t/200000.0,b4.state,a.state,b4.have,a.have,b4.parsed,a.parsed,b4.arms,a.arms,E(E_IRQBLOCKS)-ib,E(E_CALLBLOCKS)-cb0,pos,E(E_CDONE),E(E_CCOUNT),st0,E(T_STATE),E(T_BLOCKS)-bl0,card.blocks_sent-cy);}
    in_reader_code=rc; --irq_depth; c=s; dev_irq_check=true;
    if(now-t>n_.worst_irq)n_.worst_irq=now-t;
    (void)before;
    if((d.ssr&0x38u)&&(d.scr&0x40u)){ if(++storm_run>200u){++n_.storms;die("INTERRUPT STORM: SSR %02x SCR %02x IPRB %04x state %u",d.ssr,d.scr,d.iprb,E(T_STATE));} } else storm_run=0;
}
s32 gd(u32 func,u32 r4,u32 r5){
    u32 v=peek32(0x8c0000bcu); u32 keep[7]; for(int i=0;i<7;i++){c.r[8+i]=0x5a5a0000u+(u32)i*0x111u;keep[i]=c.r[8+i];}
    u64 t=now; c.sr=game_sr; in_reader_code=true; ++n_.calls;
    struct trun b4=run_state(); u32 ib=E(E_IRQBLOCKS),cb0=E(E_CALLBLOCKS),pos=E(E_CDONE),st0=E(T_STATE),bl0=E(T_BLOCKS),cy=card.blocks_sent,cn=E(E_CCOUNT),sr0=game_sr;
    u32 r=call_sh(v,r4,r5,0,func,GAME_STACK);
    in_reader_code=false;
    if(irq_trace_us&&now-t>200ull*irq_trace_us){struct trun a=run_state(); fprintf(stderr,"CALL %u -> %d, %.0f us at %.3f ms sr %x: run state %u->%u have %u->%u parsed %u->%u arms %u->%u | irq blocks +%u call +%u done %u->%u of %u->%u | stream %u->%u blocks +%u card sent +%u\n",func,(int)r,(double)(now-t)/200.0,(double)t/200000.0,sr0&0xf0u,b4.state,a.state,b4.have,a.have,b4.parsed,a.parsed,b4.arms,a.arms,E(E_IRQBLOCKS)-ib,E(E_CALLBLOCKS)-cb0,pos,E(E_CDONE),cn,E(E_CCOUNT),st0,E(T_STATE),E(T_BLOCKS)-bl0,card.blocks_sent-cy);}
    for(int i=0;i<7;i++)if(c.r[8+i]!=keep[i])die("GD call %u lost r%d",func,8+i);
    if(c.r[15]!=GAME_STACK)die("GD call %u stack %08x",func,c.r[15]);
    if((c.sr&0x700000f0u)!=(game_sr&0x700000f0u))die("GD call %u SR %08x",func,c.sr);
    if(now-t>n_.worst_call)n_.worst_call=now-t;
    return (s32)r;
}
void game_idle(u64 cycles){
    u64 end=now+cycles; c.sr=game_sr;
    while(now<end){
        if(dev_next<=now)dev_run();
        if(dev_irq_check){dev_irq_check=false;if(dev_irq_pending()){dev_take_irq();continue;}}
        now=dev_next<end?dev_next:end;
    }
    if(dev_next<=now)dev_run();
}
s32 gd_request(u32 cmd,u32 lba,u32 count,u32 dest){
    poke32(PARAMS,lba+150u);poke32(PARAMS+4,count);poke32(PARAMS+8,dest);poke32(PARAMS+12,0);
    struct req old=q; q=(struct req){true,0,lba,count,dest,count*2048u,2048u,now};
    s32 t=gd(0,cmd,PARAMS); if(t<=0)q=old; else q.token=(u32)t; return t;
}
s32 gd_check(u32 token){ return gd(1,token,STATUS); }
u32 check_data(void){
    u32 bad=0; for(u32 s=0;s<q.count;s++)for(u32 i=0;i<2048u;i++){u32 a=q.dest+s*2048u+i;u8 w=user_byte(q.lba+s,i);if(peek8(a)!=w){if(!bad++)fprintf(stderr,"  mismatch lba %u+%u byte %u: %02x want %02x\n",q.lba,s,i,peek8(a),w);} }
    if(bad)++n_.mismatches; return bad; }
void finish_req(void){q.live=false;}
#ifndef W_toy_run
struct trun run_state(void){struct trun t; memset(&t,0,sizeof t); return t;}
#else
struct trun run_state(void){ u32 a=WORKERU(W_toy_run); struct trun t; memset(&t,0,sizeof t); t.arms=peek32(a);t.shorts=peek32(a+4);t.blocks=peek32(a+8);t.returned=peek32(a+12);for(int i=0;i<3;i++)t.port[i]=peek32(a+16+4u*(u32)i);
    t.base=peek32(a+28);t.have=peek32(a+32);t.parsed=peek32(a+36);t.lba=peek32(a+40);t.lines=(u16)(peek32(a+44)&0xffffu);t.state=peek8(a+46);t.bad=peek8(a+47);t.still=peek8(a+48);t.resume=peek32(a+52);t.token=peek32(a+56);t.taken=peek8(a+60);t.short_once=peek8(a+61);return t;}
#endif
void invariants_idle(const char *where){
    /* no read pending: the channel is not ours, the module stands */
    if((d.chcr&1u)&&d.sar==0x1fe00014u)die("%s: channel 1 still armed for the SCI",where);
    if(d.rxrun)die("%s: the receiver still runs",where);
    if(run_state().state)die("%s: a run is still held (state %u)",where,run_state().state);
    if(d.cut_midbyte)die("%s: %u receptions cut inside a byte",where,d.cut_midbyte);
    if(card.protocol_errors)die("%s: card protocol errors %u",where,card.protocol_errors);
}
/* ---- load ---- */
static u8 *slurp(const char*p,size_t*n){FILE*f=fopen(p,"rb");if(!f){perror(p);exit(2);}fseek(f,0,SEEK_END);*n=(size_t)ftell(f);rewind(f);u8*b=malloc(*n+4);if(fread(b,1,*n,f)!=*n)exit(2);fclose(f);return b;}
static u32 g32(const u8*p){return (u32)p[0]|(u32)p[1]<<8|(u32)p[2]<<16|(u32)p[3]<<24;}
static void load_elf(const char*p){size_t n;u8*b=slurp(p,&n);u32 ph=g32(b+28);unsigned cnt=b[44]|b[45]<<8;for(unsigned i=0;i<cnt;i++){const u8*h=b+ph+32*i;if(g32(h)!=1)continue;u32 off=g32(h+4),va=g32(h+8),fs=g32(h+16),ms=g32(h+20);memset(ram+(va&0xffffffu),0,ms);memcpy(ram+(va&0xffffffu),b+off,fs);}free(b);}
static void p32(u32 a,u32 v){for(int i=0;i<4;i++)ram[(a&0xffffffu)+(u32)i]=(u8)(v>>8*i);}
static void p64(u32 a,u64 v){p32(a,(u32)v);p32(a+4,(u32)(v>>32));}
u32 extent_max=4000,extent_min=8,extent_down;
static void make_disc(u32 mf){
    static const u32 st[5]={0,450,45000,65000,70000},en[5]={300,1500,60000,68000,75000};static const bool au[5]={false,true,false,true,false};
    ntracks=5;next_=0;u32 cardpos=100000;memset(scache,0,sizeof scache);
    unsigned left=150;
    for(unsigned t=0;t<ntracks;t++){tracks[t]=(struct trk){st[t],en[t],au[t],next_,0};u32 blocks=((en[t]-st[t])*2352u+511u)/512u;unsigned maxe=t==2?90u:t==3?20u:12u;u32 fb=0;
        while(blocks){u32 take=extent_min+rndn(extent_max-extent_min+1u);if(take>blocks||tracks[t].count+1u>=maxe||left<=(ntracks-t)*2u)take=blocks;
            u32 gap=rndn(3)?rndn(2000):0; if(!rndn(3)&&cardpos>200000)cardpos-=0; cardpos+=gap;
            exts[next_]=(struct ext){fb,cardpos,take,(int)t};cardpos+=take;fb+=take;blocks-=take;++next_;++tracks[t].count;--left;}
    }
    if(extent_down)for(unsigned t=0;t<ntracks;t++){ /* the same pieces, each lying below the one before it on the card */
        u32 top=0;for(unsigned i=tracks[t].first;i<tracks[t].first+tracks[t].count;i++)if(exts[i].card+exts[i].blocks>top)top=exts[i].card+exts[i].blocks;
        for(unsigned i=tracks[t].first;i<tracks[t].first+tracks[t].count;i++){top-=exts[i].blocks;exts[i].card=top;} }
    memset(ram+(mf&0xffffffu),0,2172);
    p64(mf+MF_SECTORS,60000000u);p64(mf+MF_PSTART,2048);p64(mf+MF_PEND,59000000u);p32(mf+MF_TRACKS,ntracks);p32(mf+MF_EXTENTS,next_);p32(mf+MF_SESSION,45000);p32(mf+MF_BOOT_LBA,45020);p32(mf+MF_BOOT_BYTES,1000000);p32(mf+MF_TRANSPORT,K_SCI);p32(mf+MF_READER,K_ASYNC);
    for(unsigned t=0;t<ntracks;t++){u32 a=mf+MF_SLOTS+12u*t;p32(a,tracks[t].start);p32(a+4,tracks[t].end);p32(a+8,(ntracks+tracks[t].first)|tracks[t].count<<16|(tracks[t].audio?0u:4u)<<24);}
    for(unsigned i=0;i<next_;i++){u32 a=mf+MF_SLOTS+12u*(ntracks+i);p32(a,exts[i].file_block);p32(a+4,exts[i].card);p32(a+8,exts[i].blocks);}
}
const char *build_dir;
static void path(char*o2,const char*f){sprintf(o2,"%s/%s",build_dir,f);}
void boot(u32 seed){ if(getenv("IRQ_TRACE"))irq_trace_us=(u32)atoi(getenv("IRQ_TRACE"));
    char p[512]; in_reader_code=false; rnd_seed(seed); disc_seed=mix(seed); edc_init(); memset(ram,0,sizeof ram); cache_drop_all(); memset(&c,0,sizeof c); memset(&n_,0,sizeof n_); memset(&q,0,sizeof q); now=1000; storm_run=0; irq_depth=0; min_sp_aux=min_sp_low=0xffffffffu;
    dev_reset(); memset(&o,0,sizeof o); o.corrupt_lba=o.corrupt_always=o.bad_token_lba=0xffffffffu; o.gap_max=3; o.dma_lat=60;
    path(p,"resident-sci.elf");load_elf(p);
    watch(DEFAULT_CB);watch(R_kui_vmu_observe_low_failure);
    watch_write=ww;
    p32(0x8c0000bcu,0x8c001000u);p32(0x8c0000c0u,0x8c0010f0u);p32(0x8c0000e0u,0x8c000100u);
    ram[0x10100]=0x0b;ram[0x10101]=0;ram[0x10102]=9;ram[0x10103]=0; /* rts; nop */
    ram[0x10200]=0x0b;ram[0x10201]=0;ram[0x10202]=0;ram[0x10203]=0xe0; /* rts; mov #0,r0 */
    u32 mf=0x8ce00000u,cd=0x8ce01000u,dp=0x8ce01100u,ws=0x8ce02000u,sp=0x8cfff000u;
    make_disc(mf);
    p32(cd+ST_TRANSPORT,K_SCI);p64(cd+ST_BLOCKS,60000000u);ram[(cd+ST_HC)&0xffffffu]=1;ram[(cd+ST_READY)&0xffffffu]=1;ram[(cd+ST_SLOW)&0xffffffu]=0;
    c.sr=SR_MD|0xf0u;c.vbr=GAME_VBR;
    p32(sp,ws);
    u32 r=call_sh(R_start,mf,cd,0x8c001000u,dp,sp); if(r)die("resident init %d",(int)r);
    cache_flush_all();
    /* the owner stage: lease, map and region bound */
    u32 bc=R_kui_vmu_observe_boot_control; p32(bc+8,3);p32(bc+12,LEASE&0x1fffffffu);
    u32 own=LEASE+0x11000u; memcpy(ram+(own&0xffffffu),ram+(mf&0xffffffu),2172); memcpy(ram+(REGION&0xffffffu),ram+(ws&0xffffffu),0x760);
    r=call_sh(R_kui_vmu_native_background_manifest_bind,mf,own,0,0,sp-64); if(r!=1)die("bind %d",(int)r);
    cache_flush_all();
    size_t wn,rn;path(p,"native-worker.bin");u8*wb=slurp(p,&wn);path(p,"native-worker.reloc");u8*wr=slurp(p,&rn);
    memset(ram+(LEASE&0xffffffu),0,0x11000);memcpy(ram+(LEASE&0xffffffu),wb,wn);u32 base=g32(wr+24),cnt=g32(wr+28);
    for(u32 i=0;i<cnt;i++){u32 at=g32(wr+72+8*i),v=g32(wr+76+8*i);p32(LEASE+at,(v&0xe0000000u)+(LEASE&0x1fffffffu)+(v&0x1fffffffu)-(base&0x1fffffffu));} free(wb);free(wr);
    p32(bc+8,4);p32(bc+32,(LEASE|0x20000000u)+0x11000u);p32(bc+40,WORKER(W_kui_vmu_native_passive_terminal));p32(bc+52,LEASE+0x100u);
    /* a transaction the lease accepts: must lie in the worker: overwrite a spare spot of its .bss? use an rts stub at the pinned entry */
    /* SDK route */
    for(u32 i=0;i<0x200;i+=4)p32(GAME_VBR+0x200u+i,DEFAULT_CB);
    p32(GAME_VBR+0x25cu,R_kui_retail_sdk_sci_entry);p32(GAME_VBR+0x260u,R_kui_retail_sdk_sci_entry);
    p32(REGION+V600+4*13,DEFAULT_CB);p32(REGION+V600+4*14,GAME_VBR);p32(REGION+V600+4*12,0x53434931u);
    /* auxiliary */
    path(p,"native-ra-aux.elf");load_elf(p);
    for(u32 i=0;i<4;i++){p32(A__native_ra_stack_bottom+4*i,0x4b524147u);p32(A__native_ra_stack_top-16+4*i,0x4b524147u);}
    u32 cf=0x8c012000u;u32 w[24]={1,96,REGION,peek32(0x8c004028u),0xac428000u,0x2d000u,LEASE&0x1fffffffu,0x47000u,0,0,0,0,0,0,0,0,0,0,0,0,1,0,WORKER(W_kui_toy_cdda_player_visit),WORKERU(W_kui_toy_cdda_mail)};
    for(int i=0;i<24;i++)p32(cf+4u*(u32)i,w[i]);
    r=call_sh(A_kui_native_readahead_aux_init,cf,0,0,0,A__native_ra_stack_top-32); if(r)die("aux init %d",(int)r);
    cache_flush_all();
    p32(REGION+V600+4,A_kui_native_readahead_aux_context);p32(REGION+V600,A_kui_native_readahead_aux_visit);
    min_sp_aux=min_sp_low=0xffffffffu; n_.irqs=0;
    game_sr=SR_MD; now+=1000000;
}
