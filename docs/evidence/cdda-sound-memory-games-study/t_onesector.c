/* SPDX-License-Identifier: GPL-3.0-only */
/* The read of a sound bank, one request against one request a sector, on the linked reader.
 * usage: t_onesector BUILD POLL_US COPY_US FIRST_GAP [MASKED]: MASKED 1 keeps interrupts masked during the copy */
#include "harness.h"
int main(int argc,char**argv){ extern const char*build_dir; build_dir=argv[1];
    u32 poll=argc>2?(u32)atoi(argv[2]):20u, copy=argc>3?(u32)atoi(argv[3]):300u, fg=argc>4?(u32)atoi(argv[4]):600u,masked=argc>5?(u32)atoi(argv[5]):0u;
    static const u32 banks[]={18,118,176,425,474,841};
    extern u32 extent_min,extent_max;
    if(setjmp(stop_env)){printf("STOP %d %s\n",stop_code,stop_text);return 1;}
    printf("poll every %u us, copy %u us a sector%s, card's first gap up to %u clocks\n",poll,copy,masked?" with interrupts masked":"",fg);
    for(unsigned b=0;b<sizeof banks/sizeof banks[0];b++){ u32 n=banks[b]; double ms[2]; u64 wc[2]={0,0},wi[2]={0,0}; u32 bad=0,over=0;
        for(int way=0;way<2;way++){ extent_min=3000;extent_max=4000; boot(11); o.gap_max=2;o.first_gap=fg;o.busy=4; gd(3,0,0); game_sr=SR_MD;
            n_.worst_irq=n_.worst_call=0; u32 lba=45100u; u64 a=now; u32 reads=way?n:1u,cnt=way?1u:n,dest=way?0x8c00eb00u:0x8c600000u;
            for(u32 r=0;r<reads;r++){ s32 t=gd_request(17,lba+r*cnt,cnt,dest); if(t<=0)die("refused");
                for(;;){ game_idle(poll*200ull); gd(2,0,0); s32 st=gd_check((u32)t); if(st!=1){if(st!=2)die("failed");break;} }
                if(check_data())bad++; q.live=false; if(way){if(masked)game_sr=SR_MD|0xf0u;game_idle(copy*200ull);game_sr=SR_MD;} }
            ms[way]=(double)(now-a)/200000.0; wc[way]=n_.worst_call; wi[way]=n_.worst_irq; over+=d.overruns; }
        printf("%4u sectors: one request %7.1f ms (%.2f MB/s) | one a sector %7.1f ms (%.2f ms each, %.2f MB/s) | worst call %.2f/%.2f ms irq %.2f/%.2f ms | wrong %u overruns %u\n",
            n,ms[0],n*2048.0/ms[0]/1000.0,ms[1],ms[1]/n,n*2048.0/ms[1]/1000.0,wc[0]/200000.0,wc[1]/200000.0,wi[0]/200000.0,wi[1]/200000.0,bad,over); }
    return 0; }
