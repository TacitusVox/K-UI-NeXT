#include "harness.h"
int main(int argc,char**argv){ extern const char*build_dir; build_dir=argv[1]; (void)argc; if(setjmp(stop_env)){printf("STOP %s\n",stop_text);return 1;}
    for(int mask=0;mask<2;mask++){ boot(21); gd(3,0,0); game_sr=SR_MD|(mask?0xf0u:0u); s32 t=gd_request(17u,45500u,3500,0x8c500000u); if(t<=0)die("refused"); u64 t0=now; s32 st; do{game_idle(1000000u+rndn(4000000));gd(2,0,0);st=gd_check((u32)t);}while(st==1);
        printf("%s: 3,500 sectors: status %d, wrong %u, %.2f MB/s, runs %u blocks %u, bad dma %u stray %u, worst call %.1f irq %.1f ms\n",mask?"masked":"open",st,check_data(),3500*2048/1e6/((double)(now-t0)/200e6),run_state().arms,run_state().blocks,n_.dma_bad,n_.cpu_bad,(double)n_.worst_call/200000.0,(double)n_.worst_irq/200000.0); invariants_idle("end"); }
    return 0; }
