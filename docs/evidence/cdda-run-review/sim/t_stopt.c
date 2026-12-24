#include "harness.h"
/* t_stopt DIR: SCI stopped once (SCR=0) during a run or during the single block before it; time to the read's end, by call period */
int main(int argc,char**argv){ extern const char*build_dir; build_dir=argv[1]; (void)argc; static const u32 per[4]={200,1000,16667,33333};
    for(int where=0;where<2;where++)for(int p=0;p<4;p++){ static double worst,sum,wc; static u32 n,stuck,bad; worst=sum=wc=0;n=stuck=bad=0; static u32 seed;
        for(seed=1;seed<=20;seed++){ if(setjmp(stop_env)){++bad;continue;} boot(seed); gd(3,0,0); game_sr=SR_MD; s32 t=gd_request(17,45100u+rndn(1000),100,0x8c600000u);
            int want=where?0:1; for(int i=0;i<60000&&!(E(T_STATE)==2u&&(int)(run_state().state==1)==want);i++){game_idle(2000);if(i%50==49)gd_check((u32)t);} game_idle(rndn(20000)); if(!(E(T_STATE)==2u&&(int)(run_state().state==1)==want))continue;
            sci_scr0(); u64 t0=now; s32 st=1; n_.worst_call=0; while(now-t0<200000ull*30000ull){game_idle((u64)per[p]*200u);st=gd_check((u32)t);if(st!=1)break;}
            double ms=(double)(now-t0)/200000.0; if(st==1)++stuck; else if(st!=2||check_data())++bad; else {++n;sum+=ms;if(ms>worst)worst=ms;} if((double)n_.worst_call/200000.0>wc)wc=(double)n_.worst_call/200000.0; q.live=false; }
        printf("%s, %s, a call every %.1f ms: ended right %u (mean %.0f, worst %.0f ms), still loading after 30 s %u, other %u, longest call %.0f ms\n",argv[1]+13,where?"stopped in the single block":"stopped in a run",(double)per[p]/1000.0,n,n?sum/n:0.0,worst,stuck,bad,wc); }
    return 0; }
