#include "harness.h"
/* t_fuzz DIR SEED0 SEEDS READS MODE : random calls, aborts, masks, faults */
static u32 g_sar,g_dar,g_tcr,g_chcr; static u16 g_iprb; static bool foreign_used;
static void game_channel(void){ /* the game sets channel 1's registers while no read of ours owns it */
    g_sar=0x0c100000u+(rnd()&0xfffe0u);g_dar=0x0c200000u+(rnd()&0xfffe0u);g_tcr=rnd()&0xfffu;g_chcr=0x12c0u|(rndn(2)?0x4u:0);d.sar=g_sar;d.dar=g_dar;d.tcr=g_tcr;d.chcr=g_chcr; }
static u32 low_left,windows;
static void check_idle(const char *w){
    /* the low reader's own single block may still be arriving after an abort */
    if(E(T_STATE)==2u&&d.dar>=0x0c428000u&&d.dar<=0x0c455000u){++windows;return;}
    for(int i=0;i<4&&E(T_STATE)==2u;i++){ if(run_state().state)die("%s: run held",w); if(!(d.dar>=(REGION&0x1fffffffu)&&d.dar<((REGION+0x760u)&0x1fffffffu)))die("%s: reception into %08x",w,d.dar); ++low_left; game_idle(90000); if(E(T_STATE)==2u)gd(4,PARAMS+128,0); } invariants_idle(w);
    if(!foreign_used&&(d.sar!=g_sar||d.dar!=g_dar||d.tcr!=g_tcr||d.chcr!=g_chcr))die("%s: channel 1 not restored: %08x %08x %06x %08x want %08x %08x %06x %08x",w,d.sar,d.dar,d.tcr,d.chcr,g_sar,g_dar,g_tcr,g_chcr);
    if(d.iprb!=g_iprb)die("%s: IPRB %04x want %04x",w,d.iprb,g_iprb);
    if(d.dmaor!=0x8201u&&!foreign_used)die("%s: DMAOR %x",w,d.dmaor);
}
static const char *mode; static bool has(char ch){return strchr(mode,ch)!=NULL;}
static u32 iprb_wipes,table_wipes; static u32 ram_reads; static u64 ram_bad; static u32 loan_ok,loan_busy,loan_busy_idle;
static void loan_setup(void){u32 a=(LEASE+0x10120u)&0xffffffu;ram[a]=0x0b;ram[a+1]=0;ram[a+2]=0;ram[a+3]=0xe0;u32 b=(R_kui_vmu_observe_boot_control+52u)&0xffffffu,v=LEASE+0x10120u;for(int i=0;i<4;i++)ram[b+(u32)i]=(u8)(v>>8*i);}
static s32 loan(void){extern bool in_reader_code;c.sr=SR_MD|0xf0u;in_reader_code=true;s32 r=(s32)call_sh(R_kui_vmu_observe_sd_lease,LEASE+0x10120u,0x8c011100u,0,0,LEASE+0x11000u-64u);in_reader_code=false;if(r==0)++loan_ok;else if(r==1)++loan_busy;else die("loan fault %d",r);return r;}
int main(int argc,char**argv){
    extern const char*build_dir; extern int irq_sr_mode; build_dir=argv[1]; u32 s0=(u32)atoi(argv[2]),seeds=(u32)atoi(argv[3]),reads=(u32)atoi(argv[4]); mode=argc>5?argv[5]:"";
    static u32 fails,lowa=~0u,lowr=~0u; static u64 total_reads,total_ok,total_err,total_ab,total_runs,total_short,total_blocks,total_ret,irqs,defs,mm,db,cb,long_silent,maxpolls; static double slow,wc,wi;
    for(u32 s=s0;s<s0+seeds;s++){
        volatile u32 k=0; volatile s32 last=0;
        if(setjmp(stop_env)){struct trun u=run_state();printf("SEED %u read %u: STOP %d: %s | run state %u have %u parsed %u lines %u still %u | stream %u active %u failed %u pending %u last %d | sci scr %02x ssr %02x chcr %x dar %08x tcr %x now %.3f ms\n",s,k,stop_code,stop_text,u.state,u.have,u.parsed,u.lines,u.still,E(T_STATE),E(E_ACTIVE),E(E_FAILED),E(S_PENDING),last,d.scr,d.ssr,d.chcr,d.dar,d.tcr,(double)now/200000.0);++fails;if(fails>8)break;continue;}
        boot(s); if(has('n'))loan_setup();
        g_iprb=(u16)(0x0500u|0x0003u); d.iprb=g_iprb; game_channel(); foreign_used=false;
        o.gap_max=has('g')?rndn(400):rndn(6); o.dma_lat=rndn(90); o.busy=has('b')?rndn(3000):rndn(8); o.first_gap=has('b')?rndn(4000):1+rndn(300);
        if(has('L')){o.gap_long=20000+rndn(200000);o.gap_long_every=200+rndn(2000);}
        if(has('c'))o.corrupt_every=50+rndn(3000);
        if(has('l'))o.lose_every=20000+rndn(2000000);
        irq_sr_mode=(int)rndn(2);
        gd(3,0,0);
        for(k=0;k<reads;k++){
            game_channel();
            u32 count=rndn(3)?1u+rndn(24):1u+rndn(200),lba; do lba=45000u+rndn(14800); while(lba+count>60000u); if(!rndn(3)&&q.count)lba=q.lba+q.count<59700u?q.lba+q.count:45100u;
            u32 cmd=rndn(4)?17u:16u,dest=0x8c500000u+(rndn(0x400000)&~31u); if(cmd==16u)dest+=rndn(16)*2u; if(!rndn(3))dest=(dest&0x00ffffffu)|(rndn(2)?0x0c000000u:0xac000000u);
            if(count*2048u>0x100000u)count=500;
            u32 im=rndn(4)?0u:15u; game_sr=SR_MD|im<<4;
            s32 t=gd_request(cmd,lba,count,dest); ++total_reads;
            if(t<=0)die("request refused lba %u count %u",lba,count);
            u64 t0=now; u32 polls=0,pattern=rndn(6); s32 st=1; bool aborted=false;
            u32 abort_at=has('a')&&!rndn(3)?1u+rndn(40):0;
            for(;;){
                u64 step; switch(pattern){case 0:step=600u+rndn(3000);break;case 1:step=20000u+rndn(20000);break;case 2:step=3333333ull;break;case 3:step=rndn(6)?2000u+rndn(200000):3333333u*rndn(12);break;case 4:step=200000u;break;default:step=rndn(1000000);}
                if(!rndn(200))game_sr=SR_MD|(rndn(3)?0u:15u)<<4;
                game_idle(step);
                if(has('m')&&!rndn(20)){static const u32 fn[4]={4,2,0,10};u32 f=fn[rndn(4)];if(f==0)gd(0,36,PARAMS+64);else if(f==4)gd(4,PARAMS+128,0);else if(f==10){poke32(PARAMS+160,1);gd(10,PARAMS+160,0);}else gd(2,0,0);}
                if(has('i')&&!rndn(60)){ /* the game writes the whole priority register, as its SDK does for its own devices */ d.iprb=g_iprb; extern bool dev_irq_check; dev_irq_check=true; ++iprb_wipes; game_idle(rndn(3)?rndn(400000):rndn(9000000)); }
                if(has('r')&&!rndn(150)){ /* its SDK fills its callback table anew */ for(u32 e=0x25cu;e<=0x260u;e+=4)poke32(GAME_VBR+e,DEFAULT_CB); ++table_wipes; game_idle(rndn(3)?rndn(400000):rndn(9000000)); }
                if(has('n')&&!rndn(20)){u32 pend=E(S_PENDING);if(!loan()&&pend)die("loan granted beside a pending read");}
                if(has('v')&&!rndn(6)){c.sr=SR_MD|0xf0u;extern bool in_reader_code;in_reader_code=true;c.sr=SR_MD|0xf0u;call_sh(R_kui_vmu_observe_sd_lease,0,0x4b504d50u,0,0,GAME_STACK-256);in_reader_code=false;}
                if(has('f')&&!rndn(150)){ /* another owner takes or disturbs channel 1 */
                    foreign_used=true; switch(rndn(4)){case 0:d.sar=0x0c300000u;d.dar=0x0c700000u;d.tcr=64;d.chcr=0x5401u|0x10u;break;case 1:d.chcr&=~1u;break;case 2:d.dmaor|=2u;break;default:d.dmaor|=4u;} dma_kick();
                    if(d.sar!=0x1fe00014u&&(d.chcr&1u)){/* its transfer ends */ game_idle(20000);d.chcr=(d.chcr&~1u)|2u;d.dar+=64*32;d.tcr=0;d.chcr&=~3u;}
                    if(rndn(2)){game_idle(rndn(400000));d.dmaor=0x8201u;dma_kick();} }
                if(foreign_used&&!rndn(8)){d.dmaor=0x8201u;dma_kick();}
                if(abort_at&&polls+1u>=abort_at){u32 h=rndn(3); if(h==0){s32 r=gd(8,(u32)t,0);if(r&&E(S_PENDING))die("abort %d",r); q.live=false; if(run_state().state)die("abort left a run"); if(rndn(2))check_idle("after abort call"); if(rndn(2))game_idle(rndn(4000)); gd_check((u32)t);}else if(h==1)gd(3,0,0);else gd(9,0,0);aborted=true;q.live=false;if(run_state().state)die("run left after abort/init/reset");break;}
                if(rndn(4))gd(2,0,0);
                st=gd_check((u32)t); ++polls; last=st;
                if(st!=1)break;
                if(now-t0>200000ull*(4000ull+count*40ull)+3000ull*3333333ull*0)if(polls>300000||now-t0>200000ull*120000ull)die("NO PROGRESS: %u polls, %.0f ms, count %u, done bytes %u",polls,(double)(now-t0)/200000.0,count,E(S_BYTES));
            }
            if(polls>maxpolls)maxpolls=polls;
            if(aborted){++total_ab;q.live=false;check_idle("after abort");if(rndn(2))game_idle(rndn(400000));continue;}
            if(st==2){++total_ok;mm+=check_data()?1:0; { extern u8 user_byte(u32,u32); static u64 dirty; u32 bad=0; for(u32 z=0;z<q.count;z++)for(u32 i=0;i<2048u;i++){u32 a=(q.dest+z*2048u+i)&0xffffffu; if(ram[a]!=user_byte(q.lba+z,i))++bad;} if(bad)++ram_reads; ram_bad+=bad; (void)dirty; }double r=(double)(now-t0)/200000.0-(double)count*1.6;if(r>slow)slow=r;}
            else {++total_err;if(!has('c')&&!has('l')&&!has('f')&&!has('L'))die("read failed: status %d error %u",st,E(S_ERROR));}
            q.live=false; check_idle("after read"); if(!rndn(3))game_idle(rndn(4000000));
            if(has('n')&&rndn(2)){if(!(d.chcr&1u))game_channel();u32 tries=0;while(loan()){++loan_busy_idle;if(++tries>200)die("loan never granted");game_idle(100000);}if(E(T_STATE))die("loan left stream %u",E(T_STATE));game_channel();if(rndn(2))game_idle(rndn(3000000));}
        }
        struct trun u=run_state(); total_runs+=u.arms;total_short+=u.shorts;total_blocks+=u.blocks;total_ret+=u.returned;irqs+=n_.irqs;defs+=n_.default_cb;db+=n_.dma_bad;cb+=n_.cpu_bad;
        if((double)n_.worst_call/200.0>wc)wc=(double)n_.worst_call/200.0; if((double)n_.worst_irq/200.0>wi)wi=(double)n_.worst_irq/200.0; if(min_sp_aux<lowa)lowa=min_sp_aux;if(min_sp_low<lowr)lowr=min_sp_low;
    }
    (void)long_silent;
    printf("mode '%s' seeds %u..%u: fails %u | reads %llu ok %llu failed %llu aborted %llu | mismatched %llu bad dma %llu stray cpu %llu | runs %llu short %llu blocks %llu returned %llu | irqs %llu default %llu | worst call %.0f us irq %.0f us, max polls %llu, slowest over line rate %.0f ms | stack aux %08x low %08x | low blocks left %u windows %u\n",mode,s0,s0+seeds-1,fails,(unsigned long long)total_reads,(unsigned long long)total_ok,(unsigned long long)total_err,(unsigned long long)total_ab,(unsigned long long)mm,(unsigned long long)db,(unsigned long long)cb,(unsigned long long)total_runs,(unsigned long long)total_short,(unsigned long long)total_blocks,(unsigned long long)total_ret,(unsigned long long)irqs,(unsigned long long)defs,wc,wi,(unsigned long long)maxpolls,slow,lowa,lowr,low_left,windows);
    printf("reads whose bytes were not all in RAM behind the cache at the end: %u (%llu bytes)\n",ram_reads,(unsigned long long)ram_bad);
    if(has('i')||has('r'))printf("priority rewritten %u, table refilled %u\n",iprb_wipes,table_wipes);
    if(has('n'))printf("loans ok %u busy %u (busy with no read pending %u)\n",loan_ok,loan_busy,loan_busy_idle);
    return fails!=0; }
