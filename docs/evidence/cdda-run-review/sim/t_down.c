#include "harness.h"
/* t_down DIR: reads of 200 sectors over a file in pieces of 1,000 blocks, ascending or descending on the card, a call every 16.7 ms */
int main(int argc,char**argv){ extern const char*build_dir; extern u32 extent_min,extent_max,extent_down; build_dir=argv[1]; (void)argc; extent_min=600;extent_max=600;
    if(setjmp(stop_env)){printf("STOP %s\n",stop_text);return 1;}
    for(int mask=0;mask<2;mask++)for(extent_down=0;extent_down<2;extent_down++){ boot(11); gd(3,0,0); game_sr=SR_MD|(mask?0xf0u:0u); u32 lba=45100u,reads=20; u64 busy=0; u32 a0=run_state().arms,b0=run_state().blocks; u64 wc=0;
        for(u32 k=0;k<reads;k++){ s32 t=gd_request(17u,lba,200,0x8c500000u); lba+=207u; u64 t0=now; n_.worst_call=0; s32 st; do{game_idle(3333333);st=gd_check((u32)t);}while(st==1); if(st!=2||check_data())die("read %d",st); busy+=now-t0; if(n_.worst_call>wc)wc=n_.worst_call; q.live=false; game_idle(20000000); }
        printf("%s %s, pieces %s: %u runs, %u of %u card blocks by runs, %.2f MB/s, worst call %.1f ms\n",argv[1],mask?"masked":"open",extent_down?"descending":"ascending",run_state().arms-a0,run_state().blocks-b0,reads*200u*2352u/512u,(double)(reads*200u*2048u)/1e6/((double)busy/200e6),(double)wc/200000.0); }
    return 0; }
