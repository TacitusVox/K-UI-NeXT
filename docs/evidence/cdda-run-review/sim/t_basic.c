#include "harness.h"
const char *KB;
int main(int argc,char**argv){
    extern const char*build_dir; build_dir=argc>1?argv[1]:"/tmp/rev-dma/kb1"; u32 seed=argc>2?(u32)atoi(argv[2]):1; u32 reads=argc>3?(u32)atoi(argv[3]):20; int verbose=argc>4;
    if(setjmp(stop_env)){printf("STOP code %d: %s\n",stop_code,stop_text);printf("pc ring:");for(int i=0;i<24;i++)printf(" %08x",pc_ring[(pc_ringi-1u-(unsigned)i)&63u]);puts("");return 1;}
    boot(seed); printf("booted; vector %08x\n",peek32(0x8c0000bcu));
    s32 r=gd(3,0,0);printf("INIT %d\n",r);
    for(u32 k=0;k<reads;k++){
        u32 count=1u+rndn(60),lba=45000u+rndn(14000),dest=0x8c500000u+(rndn(0x200000)&~31u);
        s32 t=gd_request(17,lba,count,dest); if(t<=0){printf("refused\n");continue;}
        u64 t0=now;u32 polls=0;s32 st;u64 step=20000ull+rndn(3)*1000000ull;
        for(;;){game_idle(step);gd(2,0,0);st=gd_check((u32)t);++polls;if(st!=1)break;if(polls>200000)die("never ends");}
        u32 bad=st==2?check_data():0; struct trun u=run_state();
        if(verbose||bad||st!=2)printf("read %u lba %u count %u: status %d polls %u ms %.2f (%.2f MB/s) bad %u; runs %u shorts %u blocks %u returned %u err %u\n",k,lba,count,st,polls,(double)(now-t0)/200000.0,(double)count*2048.0/((double)(now-t0)/200.0),bad,u.arms,u.shorts,u.blocks,u.returned,E(S_ERROR));
        finish_req(); invariants_idle("after read");
    }
    struct trun u=run_state();
    printf("done: calls %u irqs %u default %u dma_bad %u cpu_bad %u mism %u worst call %.1f us worst irq %.1f us; runs %u shorts %u blocks %u returned %u; overruns %u resets %u cmd18 %u cmd12 %u; aux stack low %08x res %08x icount %llu\n",n_.calls,n_.irqs,n_.default_cb,n_.dma_bad,n_.cpu_bad,n_.mismatches,(double)n_.worst_call/200.0,(double)n_.worst_irq/200.0,u.arms,u.shorts,u.blocks,u.returned,d.overruns,d.module_resets,card.cmd18,card.cmd12,min_sp_aux,min_sp_low,(unsigned long long)icount);
    return 0; }
