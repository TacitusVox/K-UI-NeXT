#include "harness.h"
/* delivered rate against how often the game calls, interrupts open or masked */
int main(int argc,char**argv){ extern const char*build_dir; build_dir=argv[1]; (void)argc;
    static const u32 per_us[]={50,1000,4000,16667,33333,50000,66667,100000}; static const u32 cnt[]={3,8,16,32,200};
    if(setjmp(stop_env)){printf("STOP %d %s\n",stop_code,stop_text);return 1;}
    for(int mask=0;mask<2;mask++)for(unsigned ci=0;ci<5;ci++){ printf("%s count %3u:",mask?"masked":"open  ",cnt[ci]);
        for(unsigned pi=0;pi<8;pi++){
            extern u32 extent_min,extent_max; extent_min=3000;extent_max=4000; boot(7); o.gap_max=2; o.first_gap=600; o.busy=4; gd(3,0,0); game_sr=SR_MD|(mask?0xf0u:0u);
            u64 a=now,busy=0; u32 total=0; u32 reads=cnt[ci]==200?3:12; u32 lba=45100u; u64 wi=0,wc=0;
            for(u32 r=0;r<reads;r++){ lba+=cnt[ci]+37u; s32 t=gd_request(17,lba,cnt[ci],0x8c600000u); if(t<=0)die("refused"); u64 s=now; n_.worst_irq=n_.worst_call=0;
                for(;;){ game_idle(per_us[pi]*200ull); gd(2,0,0); s32 st=gd_check((u32)t); if(st!=1){if(st!=2)die("failed");break;} }
                busy+=now-s; total+=cnt[ci]*2048u; if(check_data())die("data"); q.live=false; if(n_.worst_irq>wi)wi=n_.worst_irq; if(n_.worst_call>wc)wc=n_.worst_call; }
            (void)a; printf(" %6.2f",(double)total/((double)busy/200.0)); if(ci==4)printf("[c%.1f i%.1f]",(double)wc/200000.0,(double)wi/200000.0); }
        puts(""); }
    puts("columns: calls every 0.05 1 4 16.7 33.3 50 66.7 100 ms; MB/s; [worst call ms, worst interrupt ms]");
    return 0; }
