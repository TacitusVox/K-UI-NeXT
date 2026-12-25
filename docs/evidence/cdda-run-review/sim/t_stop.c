#include "harness.h"
/* the SCI is stopped under the reader at a chosen moment: does the read end (either way)? */
static const char *what[]={"SCR=0 once","MSTP0 set and left","MSTP0 pulse","DMAOR NMIF set and left","DMAOR DME off and left","CHCR1 DE cleared once","channel 1 taken (SAR/DAR/CHCR), idle after","SCR=0 in the first single block","MSTP0 left, first single block","MSTP0 pulse, first single block","card dead (all 0xff)","card dead and mute"};
int main(int argc,char**argv){ extern const char*build_dir; build_dir=argv[1]; int per=argc>2?atoi(argv[2]):200;
    for(int k=0;k<12;k++)for(int mask=0;mask<2;mask++){
        static u32 ended_ok,ended_bad,stuck,fault,wrong; static u64 worst; static double stuck_ms; ended_ok=ended_bad=stuck=fault=wrong=0; worst=0;
        static u32 seed; static char sample[300]; sample[0]=0;
        for(seed=1;seed<=30;seed++){
            if(setjmp(stop_env)){ if(stop_code==1)++fault; else {++wrong; snprintf(sample,sizeof sample,"%s",stop_text);} continue; }
            boot(seed); gd(3,0,0); game_sr=SR_MD|(mask?0xf0u:0u);
            s32 t=gd_request(17,45100u+rndn(1000),60,0x8c600000u); if(t<=0)die("refused");
            if(k>=7&&k<=9){ /* while the low reader's single block arrives */ for(int i=0;i<4000&&!(E(T_STATE)==2u&&run_state().state==0);i++){game_idle(2000);} game_idle(rndn(20000)); if(!(E(T_STATE)==2u&&run_state().state==0)){continue;} }
            else { u32 n=1+rndn(8); for(u32 i=0;i<n;i++){gd_check((u32)t);game_idle(200000u+rndn(400000));} }
            switch(k){case 0:case 7:sci_scr0();break;case 1:case 8:sci_stop_mstp();break;case 2:case 9:sci_stop_mstp();d.stbcr&=~1u;break;case 3:d.dmaor|=2u;dma_kick();break;case 4:d.dmaor&=~1u;dma_kick();break;case 5:d.chcr&=~1u;dma_kick();break;
                case 6:d.chcr=0;d.sar=0x0c300000u;d.dar=0x0c700000u;d.tcr=0;d.chcr=0x5442u;dma_kick();break; case 10:card.dead=true;break;case 11:card.dead=true;o.dead_mute=true;break;}
            u64 t0=now; s32 st=1; u32 polls=0; n_.worst_call=0;
            while(now-t0<200000ull*20000ull){ game_idle((u64)per*200u); st=gd_check((u32)t); ++polls; if(st!=1)break; if(polls>40000)break; }
            if(n_.worst_call>worst)worst=n_.worst_call;
            if(st==2){if(check_data())++wrong;else ++ended_ok;} else if(st==1){++stuck;struct trun u=run_state();stuck_ms=(double)(now-t0)/200000.0;snprintf(sample,sizeof sample,"stuck %.0f ms, %u polls: run state %u stream %u scr %02x ssr %02x chcr %x stbcr %x token gap %u retries %u",stuck_ms,polls,u.state,E(T_STATE),d.scr,d.ssr,d.chcr,d.stbcr,0u,E(E_RETRIES));} else ++ended_bad;
            q.live=false;
        }
        printf("%-46s %s: ok %2u, failed status %2u, fault page %2u, STUCK %2u, other %2u, worst call %.1f ms %s\n",what[k],mask?"masked":"open  ",ended_ok,ended_bad,fault,stuck,wrong,(double)worst/200000.0,sample);
    }
    return 0; }
