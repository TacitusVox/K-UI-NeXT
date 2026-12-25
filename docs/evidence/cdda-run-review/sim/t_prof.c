#include "harness.h"
/* cycles and instructions of one visit that sorts N blocks: a run left alone, then one call */
extern u64 prof_n[0x40000]; extern u64 cache_miss,cache_wb;
int main(int argc,char**argv){ extern const char*build_dir; build_dir=argv[1]; (void)argc;
    if(setjmp(stop_env)){printf("STOP %d %s\n",stop_code,stop_text);return 1;}
    for(int mask=0;mask<2;mask++){
    boot(5); o.gap_max=2; gd(3,0,0); game_sr=SR_MD|(mask?0xf0u:0u);
    s32 t=gd_request(17,45010u,100,0x8c600000u); if(t<=0)die("refused");
    for(int i=0;i<60;i++){ u64 a=now,ic=icount,m0=cache_miss,w0=cache_wb; struct trun u=run_state(); u32 ir=n_.irqs; game_idle(i<8?200000u:i<14?2000000u:12000000u); u64 idle=now-a; struct trun w=run_state(); u32 ib=w.blocks-u.blocks; double wi=(double)n_.worst_irq/200.0; n_.worst_irq=0; u32 irq=n_.irqs-ir; u64 iic=icount-ic;
        a=now;ic=icount;m0=cache_miss;w0=cache_wb;u=run_state();s32 st=gd_check((u32)t);w=run_state();
        printf("mask %d call %2d: idle %.1f ms (irqs %u, %u blocks, irq %.0f us, %llu instr) | call: %.1f us %llu instr %llu misses %llu writebacks, %u run blocks, status %d state %u stream %u\n",mask,i,(double)idle/200000.0,irq,ib,wi,(unsigned long long)iic,(double)(now-a)/200.0,(unsigned long long)(icount-ic),(unsigned long long)(cache_miss-m0),(unsigned long long)(cache_wb-w0),w.blocks-u.blocks,st,w.state,E(T_STATE)); if(st!=1){printf("bad %u\n",check_data());break;} }
    }
    return 0; }
